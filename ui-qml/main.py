import os,sys
from pathlib import Path
from PyQt6.QtCore import QUrl
from PyQt6.QtGui import QGuiApplication
from PyQt6.QtQml import QQmlApplicationEngine
from backend import Backend
if __name__=="__main__":
    os.environ.setdefault("QT_QUICK_CONTROLS_STYLE","Fusion")
    app=QGuiApplication(sys.argv)
    engine=QQmlApplicationEngine()
    backend=Backend()
    engine.rootContext().setContextProperty("backend",backend)
    engine.load(QUrl.fromLocalFile(str(Path(__file__).with_name("Main.qml"))))
    if not engine.rootObjects():sys.exit(1)
    sys.exit(app.exec())
