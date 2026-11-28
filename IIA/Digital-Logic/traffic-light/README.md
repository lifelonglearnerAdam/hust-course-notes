# 交通灯状态机（Logisim 仿真）

打开 `traffic-light.circ` 的 `main`。拨动 `MR`（主路请求）、`SR`（次路请求）、`H`（高峰）和 `Online`（紧急请求），观察灯和两位倒计时。一个值得暂停的时刻是主路从 04 减到 03：黄灯开始，但计数器不应重新装载。不同状态下紧急请求的处理并不完全一样，次路放行要等到本轮结束。

`Verify.java` 直接加载同一电路，检查状态转移、BCD 计数与实际灯脚和数码管，不从截图猜输出。需要 JDK 17+ 和兼容的课程版 Logisim 2.15.0.2 JAR（自行获取，不随仓库发布）。在本目录执行：

```bash
java -Djava.awt.headless=true -cp "$LOGISIM_JAR" Verify.java traffic-light.circ
```

其中 `LOGISIM_JAR` 是本机 JAR 的路径。程序包含确定性的输入序列和固定种子的变化输入，失败以非零状态退出。只代表软件仿真检查；未作实物或交通工程验证。
