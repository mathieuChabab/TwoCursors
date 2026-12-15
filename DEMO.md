# Portable two-cursor demo

Connect two mouse inputs to a 64-bit Windows 10 or 11 PC, then open `TwoCursors.exe` from the USB drive. A Bluetooth mouse needs to be paired first.

To get a small confirmation first, open `Start TwoCursors.exe` and click **Yes**. This launcher does not install anything.

The app checks Windows input compatibility before starting. It selects the two mouse interfaces automatically when Windows reports exactly two. If Windows reports additional interfaces, the first two distinct device families you use normally take the two pointers. There is no identification dialog. If the built-in touchpad is not exposed as a separate mouse input, use a second external mouse.

The demo stops after 60 seconds. To stop earlier, press **Ctrl+Alt+Shift+Q** or use the tray menu. The pointers move independently. Clicks share one Windows click stream, so another pointer cannot interrupt a drag. The app uses no installer or driver and writes its diagnostics to `%APPDATA%\openMouse\openmouse.log`.

TwoCursors has no startup dialog. If nothing appears, check that two pointer devices are connected and look at the log for any errors. Windows may display its own prompt based on the PC's security settings.

This version adapts the [MIT-licensed openMouse project](https://github.com/alstonmendonca/openMouse). Its original diagnostic modes are available through `TwoCursors.exe --help`. To reproduce the executable with the MSVC build tools, run `build.cmd TwoCursors.exe`.

## Start when this USB drive is plugged in

On each PC where you want auto-start, open `USB Auto-Start Setup.exe` once from the `TwoCursors` folder on this drive. Opening setup enables auto-start for your Windows account and launches the demo. Windows starts a small helper when you sign in. It identifies this USB volume by its serial number and marker file, then launches the local copy of TwoCursors when the USB is present. The helper launches the demo once per insertion and checks for the drive about once a second. It needs no administrator access.

Open the same setup again and choose **Yes** to turn auto-start off. This removes the startup shortcut and stops the helper. The local files are kept in `%LOCALAPPDATA%\TwoCursors USB Auto-Start`. To install a newer USB build, turn auto-start off and back on. Keep the marker file in the `TwoCursors` folder on the drive.
