# 数字电路：从一张图核对一个结果

- [一位 BCD 加法器](bcd-adder.svg)：看 `9 + 9`。第一级得到二进制 `10010`，修正信号为 1；个位加 6 后是 `1000`。十进制进位取修正信号，不取第二级加法器的进位。
- [Mealy 状态表](state-table.svg)和[状态图](state-graph.svg)：先固定输入 `01`，从 `00` 看状态如何走完四步。每条边标的是“输入 / **当前**输出”。
- [74193 加计数器](counter-2-to-11.svg)、[扭环计数器](johnson-counter.svg)：一个循环的范围是 2～11，另一个从 `000` 右移六拍回到原点。
- [可变分频器原理](divider-feedback.svg)及[接线](divider-wiring.svg)：选择不同反馈线得到除以 2、4、6、8。反馈输出是窄脉冲，不保证 50% 占空比。逐拍推导见[计数器到了哪个状态才会重装？](counters.md)。

从本目录运行 `python3 draw_bcd_adder.py` 和 `python3 draw_q2_states.py`，可以逐项核对 200 种 BCD 输入组合和 16 种状态／输入组合。只需要 Python 标准库；重新绘制的 SVG 和检查结果会写入 `build/`。

`draw_multiplier.py`、`draw_p1_nand.py`、`draw_p023_nand.py`、`draw_p023_separate.py` 和 `draw_74138_multiplier.py` 分别用加法器、与非门和译码器绘制二位乘法器。这五个脚本使用 Pillow 以及源码指定的 Noto CJK、DejaVu 字体路径；生成的 PNG 在脚本旁边，同名旧图会被覆盖。仓库不附教材题图和字体文件。
