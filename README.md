techmogul/moguls project on metal surface inspector program

# Metal_inspector — numerical industrial metal-surface inspection simulator used to grade possibility of defects

The metal_inspector models an industrial metal-surface inspection pipeline using
synthetic numerical surfaces rather than photographs. Each surface is a
two-dimensional array of floating-point measurements representing observed
surface intensity.

The simulated surfaces contain normal manufacturing texture and may include
surface defects such as scratches, cracks, pits, and inclusions. The simulator
can also introduce varying illumination and measurement noise, and defects may
appear at different sizes or in combinations.

The purpose of the pipeline is to detect and localize defects from the
numerical surface measurements.

Metal detector program supplied in this environment is an intentionally imperfect
baseline. It uses a global thresholding approach and simple connected-component
analysis to grade different perfect or imperfect metal surfaces. It is expected to work on relatively clean surfaces under good room lighting but can perform poorly when illumination varies, noise increases or surface defects have different scales and/or multiple defects occur together.

Your main task is to repair and improve this existing inspection pipeline bundled into a surface defect detector program  so that defects can be detected and localized reliably under these varying conditions.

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


## Metal Surface Defect types

The metal surface simulator provided supports four synthetic defect types as: 
1   scratch
2   pit
3   inclusion
4   crack

Their descriptions are:
The metal scratches and cracks are elongated surface anomalies. Surface pits are localized
negative-intensity anomalies. Inclusions are localized positive-intensity anomalies.

Note that a surface may contain multiple defects simultaneously.

Also consider that synthetic surfaces can contain several conditions that make inspection more
difficult:

varying illumination across the surface
smooth illumination gradients
localized illumination hotspots
manufacturing texture
measurement noise
small defects
large defects
elongated defects
multiple defects on the same surface
different defect types occurring together

The final improved detector should therefore not assume that a defect can always be identified using one global intensity threshold.



