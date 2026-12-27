"""Qt testlerinin ortak uygulama nesnesi. Bir süreçte tek uygulama olabilir; ekranda pencere açılmaz."""

import os

os.environ.setdefault("QT_QPA_PLATFORM", "offscreen")

from PySide6.QtWidgets import QApplication  # noqa: E402

UYGULAMA = QApplication.instance() or QApplication([])
