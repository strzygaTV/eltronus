# obraz na kostce MGLAWICA: mglawica z gwiazdami (wlasny, liczony z szumu) + napisy
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
r = np.random.default_rng(77); W, H = 768, 1440
def fbm(seed, base, oct=7, sx=1.0):
    q = np.random.default_rng(seed); o = np.zeros((H, W)); a = 1; t = 0
    for k in range(oct):
        n = base * 2 ** k; im = Image.fromarray((q.random((int(n * H / W) + 2, int(n * sx) + 2)) * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC); o += a * np.asarray(im) / 255; t += a; a *= .55
    return o / t
y, x = np.mgrid[0:H, 0:W]; u = (x - W * .5) / W; v = (y - H * .47) / W; ang = np.arctan2(v, u); rad = np.hypot(u, v)
f = fbm(1, 3); g = fbm(2, 4); w = fbm(3, 5); sp = 0.5 + 0.5 * np.cos(2 * ang - 9 * np.sqrt(rad) + 5 * (f - .5)); cloud = np.clip((f * .9 + sp * .42 - .52) * 2.2, 0, 1) * np.exp(-(rad / .62) ** 2.2); core = np.exp(-(rad / .10) ** 1.3)
img = np.zeros((H, W, 3)) + np.array([.006, .012, .045]) + (g[..., None] * .5) * np.array([.02, .04, .14])
img += (cloud ** 1.3)[..., None] * np.array([.05, .28, .95]) + ((cloud * w) ** 2)[..., None] * np.array([.25, .75, 1.0]) * 1.5 + ((cloud * g) ** 2.5)[..., None] * np.array([.55, .30, 1.0]) * 1.6 + core[..., None] * np.array([.75, .92, 1.0])
st = np.zeros((H, W))
for k in range(900): st[r.integers(H), r.integers(W)] = r.random() ** 5
S = Image.fromarray((np.clip(st, 0, 1) * 255).astype(np.uint8)); st = np.asarray(S.filter(ImageFilter.GaussianBlur(.9))) / 255 * 5 + np.asarray(S.filter(ImageFilter.GaussianBlur(3))) / 255 * 14; img += st[..., None] * np.array([.8, .9, 1])
Image.fromarray((np.clip(img, 0, 1) ** (1 / 1.6) * 255).astype(np.uint8)).save('out/mgla.png')
