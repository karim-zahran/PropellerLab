# View the propeller in SolidWorks 2023

1. Extract the repository. In SolidWorks choose **File → Open**, select **STEP** in the file type menu, and open `Propeller_Reference.step`. Choose import as a part if prompted.
2. Select **Isometric** from View Orientation and **Zoom to Fit**. **Shaded** displays the blade surfaces cleanly. Duplicate this with `Propeller_Narrow.step` and `Propeller_Wide.step` to inspect the two alternatives.
3. To keep a SolidWorks part, choose **File → Save As → Part (*.sldprt)**. Keep the original STEP beside the part if SolidWorks imports it using an external 3D Interconnect link.

These AP214 solids use millimetres. Each propeller spans 254 mm and contains a single solid body. From the exported sections, the CAD script builds a ruled loft, closes it at the tip, patterns the second blade through 180° and joins both roots to the hub. The 12% symmetric airfoil section, root transition, 22 mm hub, 10 mm hub thickness and 5 mm central bore are demonstration geometry. The blade element model uses the exported chord and twist with its own approximate lift and drag laws.

[SolidWorks 2023 STEP import documentation](https://help.solidworks.com/2023/English/SolidWorks/sldworks/t_reading_step_iges_acis_sw.htm)

## Record a native SolidWorks ending

The included MP4 uses renders of the STEP solids. For footage of your local SolidWorks session:

1. Open the reference part and frame the whole propeller. Start with an isometric view.
2. Choose **View → Screen Capture → Record Video**. Choose **Microsoft AVI**, the **SolidWorks screen** renderer, and 30 fps. A square or near-square graphics area fits the existing demo.
3. Slowly rotate the part with the middle mouse button to show the tip and root. Record about seven seconds and choose **View → Screen Capture → Stop Video Record**.
4. To use that clip, drag the saved AVI onto `tools/Add-SolidWorks-Clip.cmd` on Windows with FFmpeg on the PATH. This keeps the first 33 seconds of the existing demo and puts your seven-second recording at the end, with the original soundtrack throughout. Open `output/PropellerLab-with-SolidWorks.mp4`. The exported recording from the SolidWorks menu contains the graphics area. A Windows screen recording that includes the application interface also works as the input.

[SolidWorks 2023 recording instructions](https://help.solidworks.com/2023/English/SolidWorks/sldworks/HIDD_RECORDVIDEO.htm)
