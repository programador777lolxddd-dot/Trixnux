from __future__ import annotations
import os, shutil, subprocess
from pathlib import Path
from PyQt6.QtCore import QObject, QProcess, QSettings, pyqtSignal, pyqtSlot, pyqtProperty
class Backend(QObject):
    terminalOutput = pyqtSignal(str)
    statusMessage = pyqtSignal(str)
    wifiChanged = pyqtSignal()
    def __init__(self):
        super().__init__()
        self.home = Path.home()
        self.cwd = self.home
        self.settings = QSettings("Trixnux Project","Trixnux UI")
        self.process = QProcess(self)
        self.process.setProcessChannelMode(QProcess.ProcessChannelMode.MergedChannels)
        self.process.readyReadStandardOutput.connect(self.onOutput)
    def onOutput(self):
        self.terminalOutput.emit(bytes(self.process.readAllStandardOutput()).decode("utf-8","replace"))
    @pyqtProperty(str, constant=True)
    def homePath(self): return str(self.home)
    @pyqtProperty(str, notify=wifiChanged)
    def wifiStatus(self):
        if not shutil.which("nmcli"): return "No disponible"
        try:
            p=subprocess.run(["nmcli","-t","-f","WIFI","general"],capture_output=True,text=True,timeout=3)
            return "Activado" if "enabled" in p.stdout else "Desactivado"
        except (OSError,subprocess.TimeoutExpired): return "No disponible"
    @pyqtSlot(bool)
    def toggleWifi(self, enabled):
        if not shutil.which("nmcli"): self.statusMessage.emit("NetworkManager no está disponible"); return
        try:
            p=subprocess.run(["nmcli","radio","wifi","on" if enabled else "off"],capture_output=True,text=True,timeout=8)
            self.statusMessage.emit("Wi-Fi actualizado" if p.returncode==0 else p.stderr.strip())
        except (OSError,subprocess.TimeoutExpired) as exc: self.statusMessage.emit(str(exc))
        self.wifiChanged.emit()
    @pyqtSlot(result="QVariantList")
    def wifiNetworks(self):
        if not shutil.which("nmcli"): return []
        try:
            p=subprocess.run(["nmcli","-t","-f","SSID,SIGNAL","device","wifi","list"],capture_output=True,text=True,timeout=6)
            return [line.rsplit(":",1)[0] for line in p.stdout.splitlines() if line]
        except (OSError,subprocess.TimeoutExpired): return []
    @pyqtSlot(str)
    def runCommand(self, command):
        cmd=command.strip()
        if cmd=="clear": self.terminalOutput.emit("\f"); return
        if cmd=="pwd": self.terminalOutput.emit(str(self.cwd)+"\n"); return
        if cmd=="cd" or cmd.startswith("cd "):
            p=(self.cwd / os.path.expanduser(cmd[3:].strip().strip(chr(34)) if cmd!="cd" else str(self.home))).resolve()
            if p.is_dir(): self.cwd=p; self.terminalOutput.emit(str(p)+"\n")
            else: self.terminalOutput.emit("No existe el directorio\n")
            return
        if self.process.state()!=QProcess.ProcessState.NotRunning: self.statusMessage.emit("Hay un comando en ejecución"); return
        self.process.setWorkingDirectory(str(self.cwd))
        self.process.start("/bin/sh",["-c",cmd])
    @pyqtSlot()
    def stopCommand(self):
        if self.process.state()!=QProcess.ProcessState.NotRunning: self.process.kill()
    @pyqtSlot(str, result="QVariantList")
    def listDir(self,path):
        try:
            items=[{"name":x.name,"path":str(x),"isDir":x.is_dir()} for x in Path(path).expanduser().resolve().iterdir()]
            return sorted(items,key=lambda e:(not e["isDir"],e["name"].lower()))[:500]
        except OSError: return []
    @pyqtSlot(str,result=str)
    def readText(self,path):
        try:
            p=Path(path)
            if p.stat().st_size>512000:return "Archivo demasiado grande"
            return p.read_text(encoding="utf-8")
        except (OSError,UnicodeError) as exc: return "Error al leer: "+str(exc)
    @pyqtSlot(str,str,result=bool)
    def saveText(self,path,text):
        try:
            p=Path(path)
            if not p.is_file() or len(text)>512000:return False
            p.write_text(text,encoding="utf-8")
            self.statusMessage.emit("Guardado")
            return True
        except OSError:return False
    @pyqtSlot(str,result=str)
    def getSetting(self,key):return str(self.settings.value(key,""))
    @pyqtSlot(str,str)
    def setSetting(self,key,value):
        if key in ("nightMode","wallpaper"):self.settings.setValue(key,value)
