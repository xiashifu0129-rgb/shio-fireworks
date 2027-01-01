# 汐夜 · 烟花导演台

点一下左侧的夜空。花火升起时，她会抬眼，河面也会染上你选的颜色。

[**下载离线导演台**](https://github.com/xiashifu0129-rgb/shio-fireworks/raw/refs/heads/main/shio.html) · [观看 12 秒演示片](https://github.com/xiashifu0129-rgb/shio-fireworks/raw/refs/heads/main/media/demo.mp4) · [查看编排示例](score.txt)

![汐夜：女孩站在河堤上望着金色烟花](media/preview.jpg)

## 先放一场烟花

把 `shio.html` 保存到手机或电脑，用支持 WebAssembly 的浏览器打开。图片、绘制引擎和声音合成代码都在这个文件里，不需要联网、账号或后台服务。默认静音，点「声音关」开启音效。

1. 看完第一轮，再点「清空」。选一种花型和颜色，点夜空放烟花，点女孩让她眨眼。
2. 选「星字」，写下 1–4 个字。火星会聚成字，再随风散开。
3. 拖动时间轴暂停。上轨是烟花，下轨是表演。点事件起点可以微调或删除，打开「网格」能看见发梢和脸部不同的运动幅度。
4. 点「留影」保存画面。想下次接着改，关闭网页前记得复制「编排码」。它是包含输入文字的普通编码，不是加密文件。

## 一张插画，怎么动起来？

这个实验从一张 AI 生成的河堤插画开始。每一帧都按当前姿态从原图取色，避免反复变形积累模糊。眼睑按手工设计的曲线覆盖虹膜，发梢随风形变，五官和发卡附近则限制拉伸。烟花的颜色和位置同时控制脸上的光、瞳孔高光和水面倒影。

- `engine.cpp`：C++ / WebAssembly 形变、近似照明、文字粒子和烟花弹道。
- `runtime.js`、`sound.js`：同一张事件表驱动动画与程序合成的风声、水声、烟花声。
- `index.tpl`、`app.js`、`code.js`：编辑器、双轨时间轴和编排码。
- `art/`：已构建的引擎和图集。参数按这张原画手工调整，不能简单替换照片自动驱动。

## 修改和导出

在项目根目录运行。已有预编译引擎，只改页面时用 Python 3 重新打包即可：

```sh
python pack.py                         # 生成 shio.html
```

修改 `engine.cpp` 后先运行 `bash build.sh`（需要支持 wasm32 的 Clang++ 和 wasm-ld），再打包。导出视频需要 Node.js、Python / Pillow 和 FFmpeg（libx264、AAC）：

```sh
node export.cjs demo.mp4               # 默认演出
node export.cjs my-show.mp4 score.txt 1280  # 换成自己的编排码文本
```

输出使用新文件名。自定义文字默认使用 Android 的 Noto Sans CJK 字体；其他系统可设置 `SHIO_FONT` 指向本地中文字体，`SHIO_FACE` 指定字体索引（单字体通常设为 `0`）。浏览器与离线导出的字形粒子可能略有差异。

可选：`setup.py` 配合 `prep.cpp`、`eyes.py` 从 `media/river.png` 重做专用图集，需要可写、可执行的 `TMPDIR`。`browser.cjs` 是面向本机 `chromium-headless` 启动器的可选交互测试，不是网页运行依赖。
