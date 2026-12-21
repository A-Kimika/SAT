import sys
import serial
import time

device = '/dev/ttyACM0'

# checksum calculation

def checksum(data):
	data = data.encode("ascii")
	cs = 0
	for i in range(0, len(data)):
		cs += data[i]
		cs = cs % 256
	return cs

# send a message over serial, terminating ';' is added at the end
# accepts the message string and the wait flag

def send(msg):
	msg = "{" + msg + "|C:" + str(checksum(msg)) + "}" + ";"
	print("OUT:", msg)
	mySerial.write(msg.encode('utf-8'))

mySerial = serial.Serial(device, 9600, timeout=1)

# main communication loop

i = 0

while True:
	try:
		waiting = mySerial.in_waiting
		receiverConnected = True
	except:
		mySerial = connectReceiver()
		receiverConnected = False
		waiting = 0
		time.sleep(5)
		

	if mySerial.in_waiting:
		try:
			line = mySerial.readline().decode('utf-8').rstrip()
			print("IN:", line)
		except:
			newEvent("error" , "could not decode input")
	send(str(i))
	i = i + 1
	time.sleep(2)