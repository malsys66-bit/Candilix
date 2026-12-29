import cv2,sys,subprocess
from post import grade
st=int(sys.argv[1]); fps=24//st
p=subprocess.Popen(f'ffmpeg -y -loglevel error -f rawvideo -pix_fmt bgr24 -s 1280x720 -r {fps} -i - -c:v libx264 -preset medium -b:v 3600k -maxrate 6500k -bufsize 9000k -pix_fmt yuv420p -g 48 -colorspace bt709 -color_primaries bt709 -color_trc bt709 -vf scale=out_color_matrix=bt709 -movflags +faststart {sys.argv[2]}'.split(),stdin=subprocess.PIPE)
for i in range(0,480,st):
    g=grade(cv2.imread(f'fr/{i:04d}.png'),i); p.stdin.write(g.tobytes())
    if i in(0,): cv2.imwrite('../www/assets/film-poster.jpg',g,[1,88])
    if i==372: cv2.imwrite('../www/assets/street.jpg',g,[1,90])
    if i==120: cv2.imwrite('../www/assets/share-film.jpg',g[24:696],[1,88])
p.stdin.close(); p.wait()
