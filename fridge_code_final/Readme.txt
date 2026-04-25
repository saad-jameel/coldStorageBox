This code contains the latest updates as of 26-05-2024

In this code: 

. New separate current sensors for each compressor is embedded

. Temperature Sensors for each cooling plate is embedded

. previous GPIOs moved to new location (details is provided) 
	. G39 is used for POT1. Remove this (not using POT anymore)
	. G4  is used for POT2. Remove this (not using POT anymore)

	
	


. Previous Details
	. G36 for VDR
	. G34 for VDR
	. G35 for VDR
	. G39 POT1 (remove this) --> ACS 712 (thodi c faulty reading)
	. G32 for DHT IN
	. G33 for DHT OUT
	. G25, 26 for SSR (Fridge and Solar)
	. G27 for Humidifier Relay
	. G14 for Scroll_Button 
	. G12 Empty (analog) --> ACS712
	. G13 for Door
	. U2_23 (SD2), U2_22 (SD3) Empty
	. U2_21 (CMD) [NO USE]
	. G23 SD_Card [MOSI]
	. G22 SCL (all)
	. TX, RX [no use]
	. G21 SDA (all)
	. G19 SD_Card [MISO]
	. G18 SD_Card [SCK]
	. G5  SD_Card [SS]
	. G17 Encoder Reader [TX2]
	. G16 Encoder Reader [RX2]
	. G4  POT2 (remove this) --> ACS712
	. G0  Encoder Switch (analog)
	. G2  Empty (analog) --> ACS712
	. G15 Empty (analog) --> ACS712
	. U2_17 (SD1), U2_18 (SD0) Empty
	. U2_19 (CLK) Empty


. Current Remarks
	. Remove POT1 and POT2
	. 


. DS18B20 Sensor Device Address
	. Found device 0 with address: 28FF641F5E48B928
	. Found device 1 with address: 28FF641F5E4A3674
	. Found device 2 with address: 28FF641F5E45F7F8
	. Found device 3 with address: 28FF641F5E4BBBC1

. INA219:
	. I have removed the Battery Current Sensor and made a logic for this.
	. Fridge current will be sensed from INA219 sensor (I have to change the address)
	