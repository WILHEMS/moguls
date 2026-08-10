#!/usr/bin/env python3
import math
import sys
from collections import deque

#A program to try and solve the faulty defects detection program
def parse_input():
    data = sys.stdin.buffer.read().split()
    if len(data) < 2:
        raise ValueError("missing width and height")
    width, height = int(data[0]), int(data[1])
    if width <= 0 or height <= 0:
        raise ValueError("invalid dimensions")
    expected = width * height
    if len(data) != expected + 2:
        raise ValueError(f"Expected {expected} surface values, got {len(data)-2}")
    return width, height, [float(x) for x in data[2:]]


def median(values):
    array = sorted(values)
    array_length = len(array)
    if not array_length:
        return 0.0
    halfarray = array_length // 2
    return array[halfarray] if array_length & 1 else 0.5 * (array[halfarray-1] + array[halfarray])


def local_background(width, height, pixels, radius):
    background = [0.0] * (width * height)
    for y in range(height):
        for x in range(width):
            vals = []
            for yy_pixels in range(max(0, y-radius), min(height-1, y+radius)+1):
                base = yy_pixels * width
                for xx_pixels in range(max(0, x-radius), min(width-1, x+radius)+1):
                    vals.append(pixels[base+xx_pixels])
            background[y*width+x] = median(vals)
    return background


def build_mask(width, height, pixels, background):
    medianpixel = median(pixels)
    mad = median([abs(v-medianpixel) for v in pixels])
    noise = 1.4826 * mad
    threshold = max(4.0, 4.0 * noise)
    residual = [pixels[i] - background[i] for i in range(width*height)]
    mask = bytearray(1 if abs(r) >= threshold else 0 for r in residual)

    cleaned = bytearray(width*height)
    for y in range(height):
        for x in range(width):
            i = y*width+x
            if not mask[i]:
                continue
            neighbors = 0
            for dy in (-1,0,1):
                for dx in (-1,0,1):
                    if dx == 0 and dy == 0:
                        continue
                    xx, yy = x+dx, y+dy
                    if 0 <= xx < width and 0 <= yy < height:
                        neighbors += mask[yy*width+xx]
            if neighbors >= 2:
                cleaned[i] = 1
    return cleaned, residual, threshold

#Find groups of connected pixels in a mask
def components(width, height, mask, residual, threshold):
    seen = bytearray(width*height)
    result = []
    directions = ((-1,-1),(0,-1),(1,-1),(-1,0),(1,0),(-1,1),(0,1),(1,1))
    for y0 in range(height):
        for x0 in range(width):
            startpixel = y0*width+x0
            if not mask[startpixel] or seen[startpixel]:
                continue
            queue = deque([(x0,y0)])
            seen[startpixel] = 1
            minx=maxx=x0; miny=maxy=y0; area=0; strength=0.0
            while queue:
                x,y=queue.popleft(); p=y*width+x
                area += 1; strength += abs(residual[p])
                minx=min(minx,x); maxx=max(maxx,x)
                miny=min(miny,y); maxy=max(maxy,y)
                for dx,dy in directions:
                    xx,yy=x+dx,y+dy
                    if 0 <= xx < width and 0 <= yy < height:
                        neighborpixel=yy*width+xx
                        if mask[neighborpixel] and not seen[neighborpixel]:
                            seen[neighborpixel]=1; queue.append((xx,yy))
            if area < 2:
                continue
            mean_strength = strength / area
            if area > 0.65*width*height and mean_strength < 2.5*threshold:
                continue
            score = mean_strength + threshold*math.log1p(area)
            result.append((minx,miny,maxx-minx+1,maxy-miny+1,score))
    result.sort(key=lambda d:(-d[4],d[1],d[0]))
    return result[:64]


def detect(width,height,pixels):
    radius=max(2,min(8,min(width,height)//8))
    background=local_background(width,height,pixels,radius)
    mask,residual,threshold=build_mask(width,height,pixels,background)
    return components(width,height,mask,residual,threshold)

#Run the detections and print results from the input provided
def main():
    try:
        width,height,pixels=parse_input()
        detections=detect(width,height,pixels)
        out=[str(len(detections))]
        out += [f"{x} {y} {ww} {hh} {score:.6f}" for x,y,ww,hh,score in detections]
        print("\n".join(out))
        return 0
    except Exception as exc:
        print(f"metal_inspector: {exc}", file=sys.stderr)
        return 2

if __name__ == "__main__":
    raise SystemExit(main())
