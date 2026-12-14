# CATCAM



DESCRIPTION 


I am building a portable digital camera from scratch. Using an ESP32-CAM module as the main microcontroller, I will connect an LCD screen for a live viewfinder, a microSD card to save photos, push buttons for the shutter and controls, and a battery circuit. 3D print a custom handheld case to fit all the electronics into a complete, working device.

PARTS LIST 

Microcontroller & Camera: ESP32-S3-CAM development board (N16R8, 16 MB Flash / 8 MB PSRAM) with an OV3660 camera module

Display: Adafruit 3.5" 480×320 TFT LCD breakout (configured in SPI mode)

Storage: microSD card (<= 32 GB, formatted as FAT32 with an MBR partition scheme)

Shutter Input: 1 × Momentary tactile push button

Power Control: 1 × 3-pin SPDT slide switch (optional, for physical on/off switching)

3 AA Alkaline Batteries 

THINGS TO IMPROVE  


1. Case with mounts to fit everything
2. Make better slots for the shutters & on/off switch
3. Slot to change batteries/rechargable battery unit
4. Update the code to be able to go view the photos using the built in touchscreen feature on the screen
5. Make the live finder more smoother
