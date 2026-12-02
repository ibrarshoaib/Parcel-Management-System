PARCEL POINT - COURIER MANAGEMENT SYSTEM
PF Semester Project

PROJECT FILES
-------------
main.cpp       Raylib user interface and admin login
module1.cpp    Parcel booking, charge calculation and record creation
module2.cpp    Parcel search, updates, tracking history and reports
records.txt    Shared text file for all parcel records
Logo.png      Updated Parcel Point brand mark used by the desktop application

APPLICATION NAME
----------------
Parcel Point

WINDOW SIZE AND DISPLAY
-----------------------
The application starts in a large normal window (1280 x 720) rather than
opening in full-screen mode. You can resize the window as needed.
Press F11 to switch to full-screen mode. Press F11 again to return to
windowed mode. The interface scales to fit the available window size.

FONT
----
The interface uses Arial and Arial Bold on Windows for clear, familiar text.

ADMIN LOGIN
-----------
Username: admin
Password: 1234

SIDEBAR
-------
1. Dashboard
2. Create New Parcel
3. Update Parcel
4. All Parcels
5. Delivery Reports

UPDATE PARCEL
-------------
The Update Parcel screen first shows only the tracking ID search field.
Enter an ID and press Find Parcel (or press Enter while the field is active).
After the parcel is found, its details are displayed. Select Edit Parcel
to show the change fields. Leave fields blank when they do not need to change.
Choose Cancelled in the status options and confirm. The parcel stays in
records.txt with status Cancelled and appears as cancelled in the parcel list
and delivery report.

RECORD FORMAT
-------------
ID|sender|senderPhone|receiver|receiverPhone|weight|charges|status|pickup|delivery|bookingDate|history|currentLocation

BUILD ON WINDOWS (MINGW)
------------------------
Make sure Raylib and MinGW are installed and configured.
Open a terminal in this project folder and run:

g++ -std=c++11 main.cpp module1.cpp module2.cpp -o parcelpoint.exe -lraylib -lopengl32 -lgdi32 -lwinmm

Then run:

.\parcelpoint.exe

RUN FROM VISUAL STUDIO CODE
---------------------------
Press Ctrl+Shift+B to run the default "ParcelPoint: Build and Run" task.
It compiles parcelpoint.exe and then launches the application. The separate
"ParcelPoint: Compile Only" task only updates the executable.

BUILD ON LINUX
--------------
g++ -std=c++11 main.cpp module1.cpp module2.cpp -o parcelpoint -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

Then run:

./parcelpoint

IMPORTANT
---------
Run the program from the folder that contains records.txt and the assets folder.
The application starts in a large window. Use F11 when full-screen is needed.
The application takes admin input through Raylib screens.
The terminal is only used to compile and start the program.
