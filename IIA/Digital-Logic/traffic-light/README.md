# 交通灯状态机（Logisim 仿真）

打开 `traffic-light.circ` 的 `main`。拨动 `MR`（主路请求）、`SR`（次路请求）、`H`（高峰）和 `Online`（紧急请求），观察灯和两位倒计时。一个值得暂停的时刻是主路从 04 减到 03：黄灯开始，但计数器不应重新装载。不同状态下紧急请求的处理并不完全一样，次路放行要等到本轮结束。

`Verify.java` 直接加载同一电路，检查状态转移、BCD 计数与实际灯脚和数码管，不从截图猜输出。需要 JDK 17+ 和兼容的课程版 Logisim 2.15.0.2 JAR（自行获取，不随仓库发布）。在本目录执行：

```bash
java -Djava.awt.headless=true -cp "$LOGISIM_JAR" Verify.java traffic-light.circ
```

要动手切换输入，在有图形桌面的同一环境运行：

```sh
java -cp "$LOGISIM_JAR" KeyboardBoard.java traffic-light.circ labels.properties
```

按空格开始／暂停时钟；顶排数字键 1～4 分别切换 `H`、`MR`、`SR` 和 `Online`，Home 让电路图居中。键盘控制只在主电路窗口生效。

`LOGISIM_JAR` 是本机兼容版本 JAR 的路径。前面的 `Verify.java` 是自动检查；程序包含确定性的输入序列和固定种子的变化输入，失败以非零状态退出。只代表软件仿真检查；未作实物或交通工程验证。
