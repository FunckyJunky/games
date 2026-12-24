import sys
from PIL import Image
tag=sys.argv[1]; K=['land','down','wood','eve','low','sea','seadown']
im=Image.new('RGB',(1640,1850)); n=0
for k in K:
    try: im.paste(Image.open(f's/wo_{tag}_{k}.jpg').resize((815,459)),((n%2)*820,(n//2)*463)); n+=1
    except Exception as e: print(e)
im.save(f's/wo_{tag}.jpg',quality=88)
