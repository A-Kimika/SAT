import sys
import serial
import time
from datetime import datetime
import threading
from tkinter import *
import numpy as np
from mpl_toolkits.mplot3d import Axes3D
import matplotlib.pyplot as plt
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
import math
from PIL import Image

# window and plot data

class plotArgs:
	fig		=	None
	win		=	None
	ax		=	None
	line		=	None
	canvas		=	None
	radarRings	=	None
	radarSpokes	=	None
	radarDot	=	None
	radarLabels	=	None
	radarHistory	=	None

class state:
	title	=	"default"
	y	=	None
	x	=	None
	ylimit	=	0
	xlimit	=	0
	times	=	None
	angles	=	None

class v3:
	xs	=	None
	ys	=	None
	zs	=	None
	tines	=	None


class event:
	date 	    =	None
	eventType   =	None
	description =	None

# initial variables
conState = False

logLines = []
logPos = 0

filters = []
filterRev = 0
shownRev = -1

R_EARTH = 6371000 # Radius of Earth in meters

states = []

tmpAlarm = 100

pt = time.monotonic()

stateIndex = 0
currentState = state()

avgCalculation = "local"

colour = "white"

device = '/dev/ttyACM0'
logFile = './event.log'
earthImage = './assets/earth.jpg'

satPos = v3()
satPos.xs = []
satPos.ys = []
satPos.zs = []
satPos.times = []

orbitDrawn = 0

currentAngle = 0

statPasses = 0
statHashErrors = 0
statParseErrors = 0
statBufferErrors = 0
statCommandErrors = 0

statResult = False

# checksum calculation

def checksum(data):
	data = data.encode("ascii")
	cs = 0
	for i in range(0, len(data)):
		cs += data[i]
		cs = cs % 256
	return cs

# load previous log entries

def loadEvents():
	try:
		f = open(logFile, "r")
		buf = ""
		for line in f:
			if line.startswith("["):
				if buf != "":
					logLines.append(buf)
				buf = line
			else:
				buf += line
		if buf != "":
			logLines.append(buf)
		f.close()
	except:
		print("log file", logFile, "does not exist")


# new log entry

def newEvent(eventType, description):
	ev = event()
	ev.date = datetime.now().strftime("%d/%m/%Y, %H:%M:%S")
	ev.eventType = eventType
	ev.description = description

	f = open(logFile, "a")
	logStr = "[" + ev.date + "]\n  " + ev.eventType + " - " + ev.description + '\n'
	
	logLines.append(logStr)	
	
	f.write(logStr)
	f.close()

# check line passes every active filter

def eventMatches(line):
	lower = line.lower()
	for f in filters:
		if f not in lower:
			return False
	return True

# add a filter, accepts the text to match

def addFilter(text):
	global filterRev

	text = text.strip().lower()

	if text == "":
		return

	if text in filters:
		return

	filters.append(text)
	filterRev += 1
	newEvent("info" , "filter added: " + text)

# remove all filters

def clearFilters():
	global filterRev

	if len(filters) == 0:
		return

	filters.clear()
	filterRev += 1
	newEvent("info" , "filters cleared")


# switch for the average calculation handling
# accepts the button to update the text with the current status

def setAvgState(btn):
	global avgCalculation

	if avgCalculation == "local":
		newEvent("info" , "now using remote average calculation")
		avgCalculation = "remote"
		send("CTM:1",True)
		btn.configure(text = "AVERAGE (remote)", bg='orange')

	elif avgCalculation == "remote":
		newEvent("info" , "now using local average calculation")
		avgCalculation = "local"	
		send("CTM:0",True)
		btn.configure(text = "AVERAGE   (local)", bg='blue')

# average of the last 10 values
# accepts the plot data for which to calculate the average

def avgPlot(pltState):
	s = 0
	if len(pltState.y) >= 10:
		for i in range(1, 11):
			s += pltState.y[len(pltState.y) - i]
		return s / 10
	return None

# build the earth sphere artist

def makeEarthSphere(ax, radius):
	try:
		img = plt.imread(earthImage)
		print(img.shape)
	except:
		newEvent("error" , "could not load earth texture: " + earthImage)
		img = np.ones((180, 360, 3)) * [63, 127, 63]
			
	u = np.linspace(0.0, 2.0 * np.pi, img.shape[1])
	v = np.linspace(0.0, np.pi, img.shape[0])
	u, v = np.meshgrid(u, v)

	x = radius * np.cos(u) * np.sin(v)
	y = radius * np.sin(u) * np.sin(v)
	z = radius * np.cos(v)

	facecolours = img/255

	return ax.plot_surface(x, y, z, facecolors = facecolours, antialiased = False, shade = False, rstride=1, cstride=1)

# z-sorting helper

def isBehindEarth(x, y, z, elev, azim):
	phi = math.radians(azim)
	theta = math.radians(elev)
	vx = math.cos(theta) * math.cos(phi)
	vy = math.cos(theta) * math.sin(phi)
	vz = math.sin(theta)

	d = x * vx + y * vy + z * vz
	px = x - d * vx
	py = y - d * vy
	pz = z - d * vz
	perp = math.sqrt(px*px + py*py + pz*pz)

	if perp >= R_EARTH:
		return False
	return d < math.sqrt(R_EARTH * R_EARTH - perp * perp)


# switch for the currently shown plot

def cycleState():
	global stateIndex
	global currentState
	global states

	stateIndex += 1

	if stateIndex >= len(states):
		stateIndex = 0

	if len(states) != 0:
		currentState = states[stateIndex]

# start stop satellite data transmission

def start_stop():
	global conState
	global satteliteWaiting
	if not conState:
		newEvent("info" , "start data transmission")
		send("SS:1", True)
	else:
		newEvent("info" , "stop data transmission")
		send("SS:0", True)
	satteliteWaiting = False
	conState = not conState	

# display the orbit in 3D around the earth

def orbitPlot(args, orbit_plot, orbit_hidden_plot, last_point_plot):
	global satPos
	global orbitDrawn
	global orbitView

	n = len(satPos.xs)
	view = (args.ax.elev, args.ax.azim)

	if n > 0 and len(satPos.ys) > 0 and len(satPos.zs) > 0 and (n != orbitDrawn or view != orbitView):
		vis_x, vis_y, vis_z = [], [], []
		hid_x, hid_y, hid_z = [], [], []
		prevHidden = None

		for x, y, z in zip(satPos.xs, satPos.ys, satPos.zs):
			hidden = isBehindEarth(x, y, z, args.ax.elev, args.ax.azim)

			if prevHidden is not None and hidden != prevHidden:
				vis_x.append(np.nan); vis_y.append(np.nan); vis_z.append(np.nan)
				hid_x.append(np.nan); hid_y.append(np.nan); hid_z.append(np.nan)

			if hidden:
				hid_x.append(x); hid_y.append(y); hid_z.append(z)
			else:
				vis_x.append(x); vis_y.append(y); vis_z.append(z)

			prevHidden = hidden

		orbit_plot.set_data_3d(np.array(vis_x, dtype=float), np.array(vis_y, dtype=float), np.array(vis_z, dtype=float))
		orbit_hidden_plot.set_data_3d(np.array(hid_x, dtype=float), np.array(hid_y, dtype=float), np.array(hid_z, dtype=float))
		last_point_plot.set_data_3d([satPos.xs[-1]], [satPos.ys[-1]], [satPos.zs[-1]])

		orbitDrawn = n
		orbitView = view
		args.canvas.draw_idle()

	args.win.after(50, lambda: orbitPlot(args, orbit_plot, orbit_hidden_plot, last_point_plot))


# draw the currently shown plot, accepts window data structure

def plot(args):
	global currentState
	global colour
	global currentAngle

	args.ax.patch.set_facecolor(colour)

	if currentState.title == "Distance":
		maxR = currentState.ylimit[1]
		if maxR == 0:
			maxR = 200

		args.ax.grid(False)
		args.ax.set_aspect('equal', adjustable='box')
		args.ax.set_xlim(-maxR, maxR)
		args.ax.set_ylim(-maxR, maxR)
		args.ax.set_xticks([])
		args.ax.set_yticks([])

		ring_x = []
		ring_y = []
		for ring in range(1, 11):
			radius = maxR * ring / 10
			for deg in range(0, 361, 3):
				a = math.radians(deg)
				ring_x.append(radius * math.cos(a))
				ring_y.append(radius * math.sin(a))
			ring_x.append(np.nan)
			ring_y.append(np.nan)
		args.radarRings.set_data(ring_x, ring_y)

		spoke_x = []
		spoke_y = []
		for deg in range(0, 360, 30):
			a = math.radians(deg)
			spoke_x.append(0)
			spoke_y.append(0)
			spoke_x.append(maxR * math.cos(a))
			spoke_y.append(maxR * math.sin(a))
			spoke_x.append(np.nan)
			spoke_y.append(np.nan)
		args.radarSpokes.set_data(spoke_x, spoke_y)

		for idx in range(10):
			radius = maxR * (idx + 1) / 10
			args.radarLabels[idx].set_text(str(int(round(radius))))
			args.radarLabels[idx].set_position((0, radius - 7))
			args.radarLabels[idx].set_visible(True)

		radar = {}
		if currentState.angles != None:
			for idx in range(len(currentState.y)):
				if len(currentState.angles) > idx:
					radar[round(currentState.angles[idx], 2)] = currentState.y[idx]

		hist_x = []
		hist_y = []
		for ang in radar:
			r = radar[ang]
			if r > maxR:
				r = maxR
			hist_x.append(r * math.cos(math.radians(ang)))
			hist_y.append(r * math.sin(math.radians(ang)))
		args.radarHistory.set_data(hist_x, hist_y)

		args.line.set_data([], [])
		if len(currentState.y) >= 1:
			r = currentState.y[len(currentState.y) - 1]
			if r > maxR:
				r = maxR
			a = math.radians(currentAngle)
			args.radarDot.set_data([r * math.cos(a)], [r * math.sin(a)])
			if currentState.times and len(currentState.times) > 0:
				args.ax.set_title(currentState.title + " - " + str(round(r, 2)) + " at " + str(currentAngle) + "° \nlast: " + currentState.times[-1].strftime("%d/%m/%Y, %H:%M:%S"))
			else:
				args.ax.set_title(currentState.title + " - " + str(round(r, 2)) + " at " + str(currentAngle) + "°")
		else:
			args.radarDot.set_data([], [])
			args.ax.set_title(currentState.title)

		args.canvas.draw_idle()
		args.win.after(50, lambda: plot(args))
		return

	args.ax.grid(True)
	args.radarRings.set_data([], [])
	args.radarSpokes.set_data([], [])
	args.radarHistory.set_data([], [])
	args.radarDot.set_data([], [])
	if getattr(args, "radarLabels", None) != None:
		for label in args.radarLabels:
			label.set_visible(False)
	args.ax.set_aspect('auto')

	if (len(currentState.x) >= 1) and (len(currentState.y) >= 1):
		n = currentState.x[len(currentState.x)-1]
		if n > currentState.xlimit:
			currentState.xlimit = n

		if currentState.times and len(currentState.times) > 0:
			args.ax.set_title(currentState.title + " - last: " + currentState.times[-1].strftime("%d/%m/%Y, %H:%M:%S"))
		else:
			args.ax.set_title(currentState.title)

		y = currentState.y
		x = currentState.x
		ylim = currentState.ylimit
		xlim = currentState.xlimit
		
		args.ax.set_ylim(ylim[0], ylim[1])
		yvals = range(ylim[0], ylim[1] + 1, 10)
		args.ax.set_yticks(yvals)
		
		args.ax.set_xlim(0, xlim)
		
		xval = [0, xlim]
		args.ax.set_xticks(xval)

		args.line.set_data(x, y)

	args.canvas.draw_idle()
	args.win.after(50, lambda: plot(args))

# main window loop
# accepts the UI elements that need updating

def loop(win, A, B, C, log_frame, firstTime):
	global receiverReady
	global satteliteWaiting
	global responseTimer
	global sendTimer
	global alarmTimer
	global errorTimer
	global logLines
	global logPos
	global filterRev
	global shownRev
	global pt
	global conState

	win.configure(background='white')

	dt = (time.monotonic() - pt)
	responseTimer += dt
	alarmTimer += dt
	errorTimer += dt
	sendTimer += dt
	pt = time.monotonic()
	
	atBottom = log_frame.yview()[1] >= 0.999

	if not conState:
		A.configure(text="START", bg='green')
	else:
		A.configure(text="STOP", bg='red')

	if receiverReady and not satteliteWaiting:
		C.configure(state=NORMAL)
	else:
		C.configure(state=DISABLED)
		
	if filterRev != shownRev:
		log_frame.delete("1.0", END)
		logPos = 0
		shownRev = filterRev

	while logPos < len(logLines):
		if eventMatches(logLines[logPos]):
			log_frame.insert(END, logLines[logPos])
		logPos += 1
		
	if atBottom or firstTime:
		log_frame.see(END)

	win.after(50, lambda: loop(win, A, B, C, log_frame, False))

# handle command line input, accepts the command to execute

def command(cmd):
	global tmpAlarm
	global sendPeriod
	
	newEvent("info" , "ran command: '" + cmd + "'")

	if cmd.startswith("setPeriod"):
		sendPeriod = float(cmd.removeprefix("setPeriod").strip("()"))

	if cmd.startswith("scan"):
		send("SCAN:" + cmd.removeprefix("scan").strip("()"), True)

	if cmd.startswith("setAngle"):
		send("O:" + cmd.removeprefix("setAngle").strip("()"), True)

	if cmd.startswith("setAlarm"):
		tmpAlarm = float(cmd.removeprefix("setAlarm").strip("()"))
		
	if cmd.startswith("getStats"):
		send("SSE:1", True)
	
	if cmd.startswith("setFan"):
		st = cmd.removeprefix("setFan").strip("()")
		match st:
			case "on":
				send("FAN:1", True)
			case "off":
				send("FAN:0", True)
			case "auto":
				send("FAN:2", True)
			case _:
				newEvent("error" , "bad argument: '" + st + "'")

	if cmd.startswith("log"):
		newEvent("note" , cmd.removeprefix("log").strip("()"))

	if cmd.startswith("send"):
		send(cmd.removeprefix("send").strip("()"), False)
	
	if cmd.startswith("addFilter"):
		addFilter(cmd.removeprefix("addFilter").strip("()"))

	if cmd.startswith("clrFilter"):
		clearFilters()


# send a message over serial, terminating ';' is added at the end
# accepts the message string and the wait flag

def send(msg, wait):
	global satteliteWaiting
	global receiverConnected
	if not receiverConnected:
		newEvent("error", "tried sending with no receiver connected")
	elif satteliteWaiting and wait:
		newEvent("error", "could not send " + msg + ", satellite not ready")
		satteliteWaiting = False
	else:
		msg = "{" + msg + "|C:" + str(checksum(msg)) + "}" + ";"

		if wait:
			satteliteWaiting = wait
		print("OUT:", msg)
		mySerial.write(msg.encode('utf-8'))

# functions to generate a report on the data collected so-far

def reportTime(obj, idx):
	if obj.times != None and len(obj.times) > idx:
		return obj.times[idx].strftime("%d/%m/%Y, %H:%M:%S")
	return "sample " + str(idx + 1)

def generateReport():
	text = ""
	text += "============================================================\n"
	text += "SATELLITE DATA REPORT\n"
	text += "Generated: " + datetime.now().strftime("%d/%m/%Y, %H:%M:%S") + "\n"
	text += "Average calculation: " + avgCalculation + "\n"
	if conState:
		text += "Data transmission: ON\n"
	else:
		text += "Data transmission: OFF\n"
	if receiverConnected:
		text += "Receiver connected: yes\n"
	else:
		text += "Receiver connected: no\n"
	if satteliteConnected:
		text += "Satellite connected: yes\n"
	else:
		text += "Satellite connected: no\n"
	text += "\n"

	for s in states:
		text += "------------------------------------------------------------\n"
		text += s.title + "\n"
		if s.y == None or len(s.y) == 0:
			text += "  No data recorded\n"
			text += "\n"
		else:
			minVal = s.y[0]
			minIdx = 0
			maxVal = s.y[0]
			maxIdx = 0
			total = 0
			for idx in range(len(s.y)):
				val = s.y[idx]
				total += val
				if val < minVal:
					minVal = val
					minIdx = idx
				if val > maxVal:
					maxVal = val
					maxIdx = idx
			mean = total / len(s.y)
			sortedY = sorted(s.y)
			if len(sortedY) % 2 == 1:
				median = sortedY[len(sortedY) // 2]
			else:
				median = (sortedY[len(sortedY) // 2 - 1] + sortedY[len(sortedY) // 2]) / 2
			sumSq = 0
			for val in s.y:
				diff = val - mean
				sumSq += diff * diff
			if len(s.y) > 1:
				stdDev = math.sqrt(sumSq / (len(s.y) - 1))
			else:
				stdDev = 0
			text += "  Samples: " + str(len(s.y)) + "\n"
			text += "  Min: " + str(round(minVal, 2)) + "  at " + reportTime(s, minIdx) + "\n"
			text += "  Max: " + str(round(maxVal, 2)) + "  at " + reportTime(s, maxIdx) + "\n"
			text += "  Mean: " + str(round(mean, 2)) + "\n"
			text += "  Median: " + str(round(median, 2)) + "\n"
			text += "  Standard deviation: " + str(round(stdDev, 2)) + "\n"
			text += "  Range: " + str(round(maxVal - minVal, 2)) + "\n"
			text += "  First: " + str(round(s.y[0], 2)) + "  at " + reportTime(s, 0) + "\n"
			text += "  Last: " + str(round(s.y[len(s.y) - 1], 2)) + "  at " + reportTime(s, len(s.y) - 1) + "\n"
			avg = avgPlot(s)
			if avg != None:
				text += "  Average of last 10: " + str(round(avg, 2)) + "\n"
			else:
				text += "  Average of last 10: n/a (<10 samples)\n"
			text += "\n"

	text += "------------------------------------------------------------\n"
	text += "Satellite Position (X/Y/Z)\n"
	if satPos.xs != None and len(satPos.xs) > 0 and len(satPos.xs) == len(satPos.ys) and len(satPos.xs) == len(satPos.zs):
		alts = []
		for idx in range(len(satPos.xs)):
			dist = math.sqrt(satPos.xs[idx] * satPos.xs[idx] + satPos.ys[idx] * satPos.ys[idx] + satPos.zs[idx] * satPos.zs[idx])
			alts.append(dist - R_EARTH)
		minAlt = alts[0]
		minIdx = 0
		maxAlt = alts[0]
		maxIdx = 0
		total = 0
		for idx in range(len(alts)):
			total += alts[idx]
			if alts[idx] < minAlt:
				minAlt = alts[idx]
				minIdx = idx
			if alts[idx] > maxAlt:
				maxAlt = alts[idx]
				maxIdx = idx
		meanAlt = total / len(alts)
		text += "  Samples: " + str(len(alts)) + "\n"
		text += "  Min altitude: " + str(round(minAlt, 2)) + " m  at " + reportTime(satPos, minIdx) + "\n"
		text += "  Max altitude: " + str(round(maxAlt, 2)) + " m  at " + reportTime(satPos, maxIdx) + "\n"
		text += "  Mean altitude: " + str(round(meanAlt, 2)) + " m\n"
		text += "  First: " + str(round(alts[0], 2)) + " m  at " + reportTime(satPos, 0) + "\n"
		text += "  Last: " + str(round(alts[len(alts) - 1], 2)) + " m  at " + reportTime(satPos, len(alts) - 1) + "\n"
	else:
		text += "  No position data recorded\n"
	text += "\n"

	filename = "report_" + datetime.now().strftime("%Y%m%d_%H%M%S") + ".txt"

	try:
		f = open(filename, "w")
		f.write(text)
		f.close()
		newEvent("info", "report generated: " + filename)
	except:
		newEvent("error", "failed to write report: " + filename)

# window initialisation

def window():
	newEvent("info" , "session start")

	global applicationRunning
	global logPos

	window = Tk()

	window.title('uwu')
	window.geometry("1200x600")
	window.minsize(1200, 600)

	window.configure(background='white')

	window.rowconfigure(0, weight=10, minsize = 400)
	window.rowconfigure(1, weight=1, minsize = 40)
	window.rowconfigure(2, weight=1, minsize = 80)
	window.rowconfigure(3, weight=1, minsize = 80)

	window.columnconfigure(0, weight=1,  minsize = 200)
	window.columnconfigure(1, weight=1,  minsize = 200)
	window.columnconfigure(2, weight=1,  minsize = 200)
	window.columnconfigure(3, weight=1,  minsize = 600)

	log_frame = Text(window, wrap=WORD)
	log_frame.grid(row=1, rowspan=3, column=3, padx=0, pady=0, sticky=N + W + E + S)

	# Command

	cmd = Entry()
	cmd.grid(row=1, column=0, columnspan=2, padx=5, pady=5, sticky=N + S + E + W)
	
	command_frame = LabelFrame(window, text = 'commands')
	command_frame.grid(row=2, rowspan=2, column=2, padx=0, pady=0, sticky=N + W + E + S)

	command_frame.columnconfigure(1, weight=3)
	command_frame.columnconfigure(2, weight=1)

	command_frame.rowconfigure(0, weight=1)
	command_frame.rowconfigure(1, weight=1)
	command_frame.rowconfigure(2, weight=1)
	command_frame.rowconfigure(3, weight=1)
	command_frame.rowconfigure(4, weight=1)
	command_frame.rowconfigure(5, weight=1)
	command_frame.rowconfigure(6, weight=1)
	command_frame.rowconfigure(7, weight=1)
	command_frame.rowconfigure(8, weight=1)
	command_frame.rowconfigure(9, weight=1)

	font = "Courier"
	fontSZ = 10

	command_1 = Label(command_frame, text = "setPeriod('s')", font=(font, fontSZ))
	command_1.grid(row=0, column=1, padx=1, pady=1, sticky=N + W)

	command_2 = Label(command_frame, text = "setAlarm('C°')", font=(font, fontSZ))
	command_2.grid(row=1, column=1, padx=1, pady=1, sticky=N + W)

	command_3 = Label(command_frame, text = "setAngle('0-360°')", font=(font, fontSZ))
	command_3.grid(row=2, column=1, padx=1, pady=1, sticky=N + W)

	command_4 = Label(command_frame, text = "scan('on/off')", font=(font, fontSZ))
	command_4.grid(row=3, column=1, padx=1, pady=1, sticky=N + W)

	command_5 = Label(command_frame, text = "log('text')", font=(font, fontSZ))
	command_5.grid(row=4, column=1, padx=1, pady=1, sticky=N + W)

	command_6 = Label(command_frame, text = "send('cmd')", font=(font, fontSZ))
	command_6.grid(row=5, column=1, padx=1, pady=1, sticky=N + W)

	command_7 = Label(command_frame, text = "addFilter('key')", font=(font, fontSZ))
	command_7.grid(row=6, column=1, padx=1, pady=1, sticky=N + W)
	
	command_8 = Label(command_frame, text = "clrFilter()", font=(font, fontSZ))
	command_8.grid(row=7, column=1, padx=1, pady=1, sticky=N + W)
	
	command_8 = Label(command_frame, text = "setFan('on/off/auto')", font=(font, fontSZ))
	command_8.grid(row=8, column=1, padx=1, pady=1, sticky=N + W)
	
	command_8 = Label(command_frame, text = "getStats()", font=(font, fontSZ))
	command_8.grid(row=9, column=1, padx=1, pady=1, sticky=N + W)

	# Control

	startButton = Button(window, text="START", bg='green', fg="white",command=lambda: start_stop())
	startButton.grid(row=2, column=0, padx=5, pady=5, sticky=N + S + E + W)

	misc = Button(window, text="REPORT", bg='firebrick', fg="white", command=generateReport)
	misc.grid(row=2, column=1, padx=5, pady=5, sticky=N + S + E + W)

	plotButon = Button(window, text="NEXT PLOT", bg='purple', fg="white",command=cycleState)
	plotButon.grid(row=3, column=1, padx=5, pady=5, sticky=N + S + E + W)
	
	sendButton = Button(window, text="EXEC", bg='yellow', fg="black", command=lambda: command(cmd.get()))
	sendButton.grid(row=1, column=2, padx=5, pady=5, sticky=N + S + E + W)

	AVG_Button = Button(window, text="AVERAGE  (local)", bg='blue', fg="white", command=lambda: setAvgState(AVG_Button))
	AVG_Button.grid(row=3, column=0, padx=5, pady=5, sticky=N + S + E + W)

	# Plot Plot

	plot_picture_frame = LabelFrame(window, text = 'plot')
	plot_picture_frame.grid(row=0, column=0, columnspan=3, padx=0, pady=0, sticky=N + S + E + W)

	plot_picture_frame.rowconfigure(0, weight=1)
	plot_picture_frame.columnconfigure(0, weight=1)

	
	plotFig, plotAx = plt.subplots()
	plotLine, = plotAx.plot([], [], color="blue")
	radarRings, = plotAx.plot([], [], 'k-', linewidth=1)
	radarSpokes, = plotAx.plot([], [], color='gray', linewidth=1, alpha=0.6)
	radarHistory, = plotAx.plot([], [], linestyle='', marker='o', color='red', alpha=0.3, markersize=6)
	radarDot, = plotAx.plot([], [], linestyle='', marker='o', color='red', alpha=1.0, markersize=10)


	plotCanvas = FigureCanvasTkAgg(plotFig, master=plot_picture_frame)
	plotCanvas.draw()

	plot_canvas_widget = plotCanvas.get_tk_widget()
	plot_canvas_widget.grid(row=0, column=0, padx=0, pady=0, columnspan=3, sticky=N + S + E + W)

	pArgs = plotArgs()

	pArgs.win = window
	pArgs.ax = plotAx
	pArgs.line = plotLine
	pArgs.canvas = plotCanvas
	

	pArgs.radarRings = radarRings
	pArgs.radarSpokes = radarSpokes
	pArgs.radarHistory = radarHistory
	pArgs.radarDot = radarDot
	
	radarLabels = []
	for i in range(10):
		radarLabels.append(plotAx.text(0, 0, "", fontsize=7, ha='center', va='center', bbox=dict(boxstyle="round,pad=0.2", fc="white", ec="none", alpha=0.8)))
	pArgs.radarLabels = radarLabels
	
	# Orbit Plot

	orbit_picture_frame = LabelFrame(window, text = 'orbit')
	orbit_picture_frame.grid(row=0, column=3, padx=0, pady=0, sticky=N + S)

	orbit_picture_frame.rowconfigure(0, weight=1)
	orbit_picture_frame.columnconfigure(0, weight=1)


	orbitFig, orbitAx = plt.subplots(subplot_kw = {'projection': '3d'})

	orbitCanvas = FigureCanvasTkAgg(orbitFig, master = orbit_picture_frame)
	orbitCanvas.draw()

	orbit_canvas_widget = orbitCanvas.get_tk_widget()
	orbit_canvas_widget.grid(row = 0, column = 3, padx = 0, pady = 0, sticky = N + S)

	opArgs = plotArgs()

	opArgs.fig = orbitFig
	opArgs.win = window
	opArgs.ax = orbitAx
	opArgs.line = None
	opArgs.canvas = orbitCanvas

	orbitAx.set_xlim(-9e6, 9e6)
	orbitAx.set_ylim(-9e6, 9e6)
	orbitAx.set_zlim(-9e6, 9e6)

	orbitAx.set_aspect('equal', 'box')

	orbitAx.set_xlabel('X (m)')
	orbitAx.set_ylabel('Y (m)')
	orbitAx.set_zlabel('Z (m)')
	orbitAx.set_title('Earth orbit')
	orbitAx.view_init(elev = 25, azim = 45)

	Earth = makeEarthSphere(orbitAx, R_EARTH)
	Earth.set_zorder(1)

	orbit_plot,     = orbitAx.plot([], [], [], 'bo-', label = 'Satellite Orbit', markersize = 2,  zorder=10)
	orbit_hidden_plot,  = orbitAx.plot([], [], [], 'b--', label='Orbit behind Earth', markersize=2, alpha=0.4, zorder=10)
	last_point_plot, = orbitAx.plot([], [], [], 'ro', label = 'Last Point',  markersize = 6,  zorder=10)

	for line in (orbit_plot, orbit_hidden_plot, last_point_plot):
		line.set_data_3d(np.array([], dtype=float), np.array([], dtype=float), np.array([], dtype=float))

	# loops

	loop(window, startButton, misc, AVG_Button, log_frame, True)
	plot(pArgs)
	orbitPlot(opArgs, orbit_plot, orbit_hidden_plot, last_point_plot)

	window.mainloop()

	newEvent("info" , "session end")
	applicationRunning = False

# receiver connection

def connectReceiver():
	try:
		mySerial = serial.Serial(device, 9600, timeout=1)
		receiverConnected = True
		newEvent("info" , "connected over device: " + device)
		return mySerial
	except:
		newEvent("error" , "could not open device: " + device)
		receiverConnected = False
		return None


# runtime variables

responseTimer = 0
sendTimer = 0
alarmTimer = 0
errorTimer = 0

applicationRunning = True
receiverConnected = False
receiverReady = False
satteliteConnected = True
satteliteWaiting = False
satteliteError = False
csError = False
alarmOn = False
armState = False
lastCS = None
mySerial = None

sendPeriod = 10
sendingIndex = 0
sendingState = ["SST:1", "SSH:1", "SSD:1", "SSP:1"]

# load events from file

loadEvents()

mySerial = connectReceiver()

threadRecepcion = threading.Thread (target = window)
threadRecepcion.start()

# plot data initialisation

stateTMP = state()
stateTMP.title = "Temperature"
stateTMP.y = []
stateTMP.x = []
stateTMP.ylimit = [0, 50]
stateTMP.xlimit = 0
stateTMP.times = []

stateAVGTMP = state()
stateAVGTMP.title = "Average Temperature"
stateAVGTMP.y = []
stateAVGTMP.x = []
stateAVGTMP.ylimit = [0, 50]
stateAVGTMP.xlimit = 0
stateAVGTMP.times = []

stateHUM = state()
stateHUM.title = "Humidity"
stateHUM.y = []
stateHUM.x = []
stateHUM.ylimit = [0, 100]
stateHUM.xlimit = 0
stateHUM.times = []

stateAVGHUM = state()
stateAVGHUM.title = "Average Humidity"
stateAVGHUM.y = []
stateAVGHUM.x = []
stateAVGHUM.ylimit = [0, 100]
stateAVGHUM.xlimit = 0
stateAVGHUM.times = []

stateDistance = state()
stateDistance.title = "Distance"
stateDistance.y = []
stateDistance.x = []
stateDistance.ylimit = [0, 200]
stateDistance.xlimit = 0
stateDistance.times = []
stateDistance.angles = []

states.append(stateTMP)
states.append(stateHUM)
states.append(stateDistance)

states.append(stateAVGTMP)
states.append(stateAVGHUM)

currentState = stateTMP

# main communication loop

while applicationRunning:
	if responseTimer >= 15:
		if satteliteConnected:
			newEvent("info" , "satellite connection lost")
		satteliteConnected = False
		satteliteWaiting = False
		responseTimer = 0

	if (sendTimer >= sendPeriod) and conState:
		sendingIndex = (sendingIndex + 1) % 4
		send(sendingState[sendingIndex], True)
		sendTimer = 0
	
	
	if errorTimer >= sendPeriod * len(sendingState) + 1:
		satteliteError = False
	
	waiting = 0
	
	try:
		waiting = mySerial.in_waiting
		receiverConnected = True
	except:
		newEvent("error", "receiver connection lost, reconnecting...")
		mySerial = connectReceiver()
		receiverConnected = False
		waiting = 0
		time.sleep(5)
		

	if waiting > 0:
		try:
			line = mySerial.readline().decode('utf-8').rstrip()
			print("IN:", line)
			if line.startswith('{') and line.endswith('}'):
				line = line.strip("{}")
				CS = checksum(line)
				
				mismatch = lastCS is not None
				mismatch = mismatch and (CS != lastCS)
				mismatch = mismatch and (line[0] != 'C')
				
				if(mismatch):
					csError = True
					newEvent("error" , "hash mismatch (excpected: " + str(lastCS) + ", got: " + str(CS) + ")")
				else:
					csError = False
					
				match line:
					case "RDY":
						receiverReady = True
					case "K":
						responseTimer = 0
						if not satteliteConnected:
							newEvent("info" , "satellite connected")
						satteliteConnected = True
					case "R":
						satteliteWaiting = False
					case "ERROR":
						newEvent("error" , "satellite data error")
						satteliteError = True
						errorTimer = 0
					case _:
						now = datetime.now()
						data = line.split(';')
						for entry in data:
							match entry[0]:
								case "C":
									lastCS = int(entry.removeprefix("C:"))
								case "M":
									match entry[1]:
										case "T":
											AT = float(entry.removeprefix("MT:"))
											stateAVGTMP.x.append(len(stateAVGTMP.x))
											stateAVGTMP.y.append(AT)
											stateAVGTMP.times.append(now)
										case "H":
											AH = float(entry.removeprefix("MH:"))
											stateAVGHUM.x.append(len(stateAVGHUM.x))
											stateAVGHUM.y.append(AH)
											stateAVGHUM.times.append(now)
								case "T":
									i = len(stateTMP.x)
									T = float(entry.removeprefix("T:"))
									stateTMP.x.append(i)
									stateTMP.y.append(T)
									stateTMP.times.append(now)
									if avgCalculation == "local":
										avg = avgPlot(stateTMP)
										if (avg is not None):
											stateAVGTMP.x.append(len(stateAVGTMP.x))
											stateAVGTMP.y.append(avg)
											stateAVGTMP.times.append(now)

								case "H":
									j = len(stateHUM.x)
									H = float(entry.removeprefix("H:"))
									stateHUM.x.append(j)
									stateHUM.y.append(H)
									stateHUM.times.append(now)
									if avgCalculation == "local":
										avg = avgPlot(stateHUM)
										if (avg is not None):
											stateAVGHUM.x.append(len(stateAVGHUM.x))
											stateAVGHUM.y.append(avg)
											stateAVGHUM.times.append(now)
								case "D":
									j = len(stateDistance.x)
									D = float(entry.removeprefix("D:"))
									stateDistance.x.append(j)
									stateDistance.y.append(D)
									stateDistance.times.append(now)
								case "O":
									currentAngle = float(entry.removeprefix("O:"))
									stateDistance.angles.append(currentAngle)
								case "V":
									statPasses = int(entry.removeprefix("V:"))
									statResult = True
								case "E":
									match entry[1]:
										case "C":
											statHashErrors = int(entry.removeprefix("EC:"))
										case "T":
											statParseErrors = int(entry.removeprefix("ET:"))
										case "B":
											statBufferErrors = int(entry.removeprefix("EB:"))
										case "M":
											statCommandErrors = int(entry.removeprefix("EM:"))

								case "X":
									X = float(entry.removeprefix("X:"))
									satPos.xs.append(X)
									satPos.times.append(now)
								case "Y":
									Y = float(entry.removeprefix("Y:"))
									satPos.ys.append(Y)
								case "Z":
									Z = float(entry.removeprefix("Z:"))
									satPos.zs.append(Z)
		except:
			newEvent("error" , "could not decode input")

	if statResult:
		statResult = False
		evStr = "Statistics:"
		evStr = evStr + "\n    Passed:            " + str(statPasses) 
		evStr = evStr + "\n    Hash mismatches:   " + str(statHashErrors)
		evStr = evStr + "\n    Parse errors:      " + str(statParseErrors)
		evStr = evStr + "\n    Buffer overflows:  " + str(statBufferErrors)
		evStr = evStr + "\n    Invalid commands:  " + str(statCommandErrors) 
		newEvent("info", evStr)

	if alarmTimer >= 1:
		ATlen = len(stateAVGTMP.y)
		if(ATlen >= 3):
			c1 = stateAVGTMP.y[ATlen - 1] > tmpAlarm
			c2 = stateAVGTMP.y[ATlen - 2] > tmpAlarm
			c3 = stateAVGTMP.y[ATlen - 3] > tmpAlarm
			if(c1 and c2 and c3):
				newEvent("warning" , "average temperature reached: " + str(tmpAlarm))
				send("FAN:1", True)
				alarmOn = True
			else:
				alarmOn = False
				send("FAN:0", True)
				send("FAN:2", True)
		alarmTimer = 0

		allOK = satteliteConnected
		allOK = allOK and receiverConnected
		allOK = allOK and not satteliteError
		allOK = allOK and not alarmOn
		allOK = allOK and not csError

		if(allOK):
			if armState != False:
				send("ARM:0", False)
			armState = False
			colour = "white"
		else:
			if armState != True:
				send("ARM:1", False)
			armState = True
			colour = "LightPink"
	time.sleep(0.016)