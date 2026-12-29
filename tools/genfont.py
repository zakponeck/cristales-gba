from PIL import Image, ImageDraw, ImageFont
chars=[chr(i) for i in range(32,127)]+list("áéíóúñ¡¿ü")
font=ImageFont.truetype("/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",9)
out=["static const unsigned char FONT[][8]={"]
for ch in chars:
    im=Image.new("L",(8,8),0); d=ImageDraw.Draw(im)
    d.text((0,-2),ch,fill=255,font=font)
    rows=[]
    for y in range(8):
        b=0
        for x in range(8):
            if im.getpixel((x,y))>90: b|=0x80>>x
        rows.append(b)
    out.append("{"+",".join(str(r) for r in rows)+"},")
out.append("};")
open("/home/hatch/workspace/cristales-gba/src/font.h","w").write("\n".join(out))
print("font",len(chars))
