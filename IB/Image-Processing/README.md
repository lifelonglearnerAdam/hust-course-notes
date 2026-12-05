# 给一张平面图加上布料褶皱

[`fabric.py`](fabric.py) 来自认知实习里的图像处理练习。用一张自己的色块图就能试：先对各颜色通道重采样，再叠加褶皱光照和织物纹理。调节的是像素，输入无需附带相机或位置数据。

在独立 Python 环境里试跑。第二条命令会写 `demo.png`；先确认当前目录里没有同名图片，或跳过它，换用自己的输入图。

```sh
python -m pip install numpy scipy Pillow
python -c "from PIL import Image; Image.new('RGB', (320, 180), 'teal').save('demo.png')"
python fabric.py demo.png fabric-demo.png --seed 42
```

示例按当前目录有 `fabric.py` 写；若在别处运行，请指定脚本路径。输出 PNG 和输入同尺寸；输出文件若已存在，脚本会退出。原图、实习现场照片和报告均不随脚本发布。
