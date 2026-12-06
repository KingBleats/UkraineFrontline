# ELI5 Setup & Workshop Upload Guide: Ukraine Frontline 128

Think of your mod like a **LEGO box**. Right now, all the bricks are in a zip folder on your computer. We just need to open the box in Arma Reforger's toy builder (**Workbench**), snap the real stickers on the bricks, and click the upload button.

---

## Step 1: Put the LEGO Box on Your Desk
1. Unzip the mod folder you downloaded so you have a normal folder named `UkraineFrontline128`.
2. Open **Arma Reforger Tools** on Steam.
3. Click **Add Project** -> **Add Existing Project**, find your `UkraineFrontline128` folder, and select the `addon.gproj` file inside it.
4. Double-click your project in the list to open **Workbench**.

---

## Step 2: Check for Red Squiggly Lines (Compiling)
1. Look at the top menu in Workbench and click **Workbench** -> **Script Editor** (or just press **F7** on your keyboard).
2. Look at the bottom box called **Output**.
3. If it says `Compilation successful`, you're golden! If it shows a red line with a line number, double-click that red line—it will jump right to the word that needs fixing.

---

## Step 3: Put the Real Stickers on Your Bricks (Fixing GUIDs)
Every item in Arma Reforger has a secret barcode (called a **GUID**). Our code has placeholder barcodes that need to be swapped for real ones:
1. In the main Workbench window, look at the **Resource Browser** (the file browser on the bottom left).
2. Type `AIWaypoint_Defend` in the search bar, right-click it, and click **Copy Resource Name**.
3. Open `SCR_UkraineModularConfig.c` in the Script Editor, find the placeholder defend waypoint barcode, and paste (`Ctrl + V`) the real one over it.
4. Do that same copy-and-paste trick for:
   - A bad-guy squad (`Group_FIA_FireTeam.et`)
   - A mortar shell (`Ammo_Shell_82mm_HE.et`)
   - Any custom Ukraine/Russia/Drone mod items you want to plug in later!

---

## Step 4: Glue the Brain onto the Map
1. In the Resource Browser, open `Worlds/MP/Conflict_Everon.ent` (or make a copy of it in your mod folder so you don't mess up the original).
2. Look at the **Hierarchy** list on the left and click on **`GameMode_Campaign`** (that's the brain of the game mode).
3. Look at the **Object Properties / Inspector** panel on the right, click **Add Component**, and type `SCR_UkrainePvPvEConflictComponent`.
4. Press **Ctrl + S** to save the map.

---

## Step 5: Test Play & Upload to the Workshop!
1. Click the green **Play** arrow at the top of Workbench to test it out and make sure everything loads without crashing.
2. When you're happy with it, look at the very top menu bar in Workbench and click **Workshop** -> **Publish**.
3. Type in your mod name, paste the hype README into the description box, pick a cool thumbnail picture, and click **Publish**! Everyone on PC and Xbox can now download your mod.
