"""Render fabric folds on a local image and save a new PNG."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter, ImageEnhance
from scipy.ndimage import map_coordinates, gaussian_filter, sobel


def displacement(h, w, rng):
    yr = np.linspace(0, 1, h).reshape(h, 1)
    xd = np.zeros((h, w), dtype=np.float32)

    folds = [(0.20, 1.0, 0.035), (0.50, 1.2, 0.045), (0.78, 0.9, 0.038)]
    for pos, strength, fw in folds:
        d2 = ((np.arange(w) / w - pos) ** 2) / (2 * fw ** 2)
        profile = np.exp(-d2) * strength
        xd += profile.reshape(1, w) * (1.0 + 0.7 * yr) * 0.06

    for f, a in [(0.35, 0.022), (0.9, 0.012), (2.1, 0.006)]:
        ph = rng.uniform(0, np.pi * 2)
        wave = np.sin(np.linspace(0, f * np.pi * 2, w) + ph).reshape(1, w)
        xd += wave * a * (1.0 + yr * 2.5)

    yd = np.zeros((h, w), dtype=np.float32)
    yd += yr ** 1.6 * 0.035
    for pos, strength, fw in folds:
        d2 = ((np.arange(w) / w - pos) ** 2) / (2 * (fw * 1.8) ** 2)
        profile = np.exp(-d2) * strength * 0.02
        yd += profile.reshape(1, w) * (1.0 + 0.4 * (1 - yr))

    return xd, yd

# ============================================================
def lighting(xd, yd):
    h, w = xd.shape

    dx = sobel(xd, axis=1, mode='mirror') * 18
    dy = sobel(yd, axis=0, mode='mirror') * 18

    noise = np.random.default_rng(123).standard_normal((h, w), dtype=np.float32)
    micro = gaussian_filter(noise, sigma=0.6)
    dx += sobel(micro, axis=1, mode='mirror') * 0.5
    dy += sobel(micro, axis=0, mode='mirror') * 0.5

    nm = np.sqrt(dx**2 + dy**2 + 1)
    nx, ny, nz = -dx / nm, -dy / nm, 1.0 / nm

    L = np.array([0.5, 0.3, 0.8]); L = L / np.linalg.norm(L)
    diff = nx * L[0] + ny * L[1] + nz * L[2]

    # 光照围绕1.0波动
    lit = 1.0 + (diff - np.mean(diff)) * 0.45
    lit = np.clip(lit, 0.75, 1.25)

    # 折叠深槽加暗 (保留相对关系)
    fold = 1.0 - np.abs(dx) * 0.8
    fold = np.clip(fold, 0.85, 1.0)
    lit *= fold

    # 确保均值=1.0
    lit = lit / lit.mean()

    # 底边微暗
    yg = np.linspace(1.0, 0.93, h).reshape(h, 1)
    lit *= yg

    # 边缘暗角
    m = 0.05
    jr, ir = np.arange(w).reshape(1, w) / w, np.arange(h).reshape(h, 1) / h
    edge = np.minimum(np.minimum(jr, 1 - jr) / m, np.minimum(ir, 1 - ir) / m)
    lit *= np.clip(edge, 0.92, 1.0)

    # 再次归一化确保整体亮度不丢
    lit = lit / lit.mean()

    return lit

# ============================================================
def fabric(h, w):
    noise = np.random.default_rng(99).standard_normal((h, w), dtype=np.float32)
    t = gaussian_filter(noise, sigma=0.45)
    wx = np.sin(np.arange(h).reshape(h, 1) * 0.55) * 0.5
    wy = np.sin(np.arange(w).reshape(1, w) * 0.55) * 0.5
    f = t * 0.4 + (wx + wy) * 0.6
    f = (f - f.min()) / (f.max() - f.min())
    return f * 2 - 1

def warp_img(img, xd, yd):
    h, w = img.shape[:2]
    yi, xi = np.meshgrid(np.arange(h), np.arange(w), indexing='ij')
    nx = xi + xd * w
    ny = yi + yd * h
    out = np.zeros_like(img)
    for c in range(3):
        out[:, :, c] = map_coordinates(img[:, :, c], [ny, nx], order=3, mode='reflect')
    return np.clip(out, 0, 255)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('image', type=Path)
    parser.add_argument('output', type=Path, help='New PNG file; existing files are never overwritten')
    parser.add_argument('--seed', type=int, default=42)
    args = parser.parse_args()
    if args.seed < 0 or args.output.suffix.lower() != '.png' or args.output.exists():
        parser.error('Use a nonnegative seed and a new .png path')
    with Image.open(args.image) as source:
        if min(source.size) < 2:
            parser.error('The input must be at least 2 by 2 pixels')
        img = np.asarray(source.convert('RGB'), dtype=np.float32)
    h, w = img.shape[:2]
    xd, yd = displacement(h, w, np.random.default_rng(args.seed))
    lit = lighting(xd, yd)
    warped = warp_img(img, xd, yd)
    res = np.clip(warped * lit[:, :, None], 0, 255) + fabric(h, w)[:, :, None] * (0.02 * 255)
    result = Image.fromarray(np.clip(res, 0, 255).astype(np.uint8))
    result = result.filter(ImageFilter.GaussianBlur(radius=0.3))
    result = ImageEnhance.Color(result).enhance(0.95)
    result = ImageEnhance.Contrast(result).enhance(1.04)
    with args.output.open('xb') as stream:
        result.save(stream, format='PNG')
    print(args.output)


if __name__ == '__main__':
    main()
