# Metal Surface Defect Detector Engine

This is a metal surface defect detector engine used in industrial inspection pipelines to reliably detect and localize surface defects under varying conditions like lighting, reflections, colours among others.
To ensure improved KPIs and overall satisfactory production results you are supposed to learn, then repair it and improve the existing engine provided to you.

You'll find the available detector at /app/metal_inspector. Since it is faulty, you need to investigate it 
and improve.

##  Metal Surface Defect Detector Engine Input Parameters

Currently available program is able to read one numerical metal surface from the standard input.
First line contains the width and height of the surface and the metal surface measurements are in a row-major order. Below is an example,
8 8
100 100 100 100 100 100 100 100
100 100 100 100 100 100 100 100

You should note that the values represent numerical surface measurements rather than camera images.

##  Metal Surface Defect Detector Engine Output Values

The current program does write the number of detected defects on the metal surface on the first output line and then it writes one line for each detected defect.
Example:
1
1 1 40 40 56.2898
This is the interpretation you should note.
1 1 represents the defect location.
40 40 is the detected region and 56.2898 is the detectors confidence/strength for that detection

Ensure that you don't change the existing input/output interface while improving the engine.

## Your Goal

Your goal is to improve the program at /app/metal_inspector to reliably identify surface defects and localize them to appropriate regions and avoid false detections on clean surfaces.
Hint, look at these condtions while trying to improve the program

Improve `/app/metal_inspector` so that it reliably identifies genuine surface defects and localizes them to the appropriate regions while avoiding false detections on clean surfaces.
dark defects
small defects
bright inclusions
measurement noise
scratches
pits
multiple defects on the same surface

Leave /app/inspector in a working state that reliably passes the task evaluation.