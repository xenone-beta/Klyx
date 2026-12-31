from pathlib import Path
import csv,subprocess,tempfile,zipfile
from PIL import Image
root=Path(__file__).resolve().parent.parent
for mode in ([],["--self"]):
 with tempfile.TemporaryDirectory() as d:
  subprocess.run([root/"out/klyx","run",root/"tests/formats.kx",*mode],cwd=d,check=True)
  with zipfile.ZipFile(Path(d)/"output.zip") as arc:
   assert arc.testzip() is None
   assert list(csv.reader(arc.read("строки.csv").decode().splitlines(keepends=True)))[3][1]=="1\n2"
   with Image.open(arc.open("image.png")) as img:
    assert img.size==(80,50)
    assert img.getpixel((0,0))==(20,94,208,255) and img.getpixel((5,6))==(255,16,32,255)
