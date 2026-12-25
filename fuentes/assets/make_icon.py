from pathlib import Path
from PIL import Image, ImageDraw
p = Path(__file__).parent
n = 768
im = Image.new("RGBA", (n, n))
d = ImageDraw.Draw(im)
def b(*v): return tuple(round(x*n/128) for x in v)
d.rounded_rectangle(b(3,3,125,125), radius=n*23//128,fill="#132334")
d.polygon([b(25,51),b(42,51),b(62,34),b(62,94),b(42,77),b(25,77)],fill="#ADF4CF")
for size in (31,48):
    d.arc(b(64-size,64-size,64+size,64+size),-47,47,fill="#70E0AC",width=n*7//128)
im=im.resize((256,256),Image.Resampling.LANCZOS)
im.save(p/"VolumenSeguro.png")
im.save(p/"VolumenSeguro.ico",sizes=[(16,16),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
