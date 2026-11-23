Import("env")
import os

fw_dir = env.PioPlatform().get_package_dir("framework-arduinoespressif32")
if fw_dir:
    for lib in ("Network", "Networking", "WiFi", "NetworkClientSecure"):
        inc = os.path.join(fw_dir, "libraries", lib, "src")
        if os.path.isdir(inc):
            env.Append(CPPPATH=[inc])
