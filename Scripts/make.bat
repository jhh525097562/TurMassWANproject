pyinstaller -F intelhex2strhex.py --exclude-module _bootlocale
pyinstaller -F codespace.py --exclude-module _bootlocale
pyinstaller -F ldchange.py --exclude-module _bootlocale
