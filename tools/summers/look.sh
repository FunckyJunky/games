# usage: look.sh NAME x T voices y ...   (frames go to a new folder)
D=$(mktemp -d /tmp/look.XXXX); a=(); i=10; while [ $# -ge 4 ]; do a+=("$1" "$2" "$3" "$4" "$D/$i.ppm"); shift 4; i=$((i+1)); done
./tst shot "${a[@]}"; python3 sheet.py a.png ${C:-4} "$D/*.ppm"
[ -n "$Z" ] && python3 -c "
from PIL import Image
i=Image.open('a.png'); i.resize((i.width*$Z,i.height*$Z),0).save('a.png')"
true
