# O-5 有限统一方案：先共享交付构建工具，运行时边界保持原状

结论：当前授权仓库中，没有同时允许 I/O 与宿主组合引擎的公共 Swift target。ControlSurfaceKit 的五个 target 均不得承载进程、文件、网络、时钟或回调；SurfacePlugins 也不能变成宿主引擎。因此本轮不把服务启动器、FD 凭据解析、HTTP server 或 ready 文件生命周期塞进这两个库，不声称已实现最终统一服务运行时。

**可实施的共用落点：** ControlSurfaceKit 新增 `tools/delivery_support.py` 与 `tools/tests/`，仅构建期 Python 标准库工具，无 Swift product/target、运行时 import 或新依赖。两宿主通过现有 manager 验证其完整 SHA 的干净受管 Kit，再加载该固定路径；开发克隆不作为执行源。此工具只执行调用方明确描述的静态文件复制、固定 ZIP 成员/元数据写入、哈希计算和输出盘点，不启动服务、不读取凭据、不构造合同或设备发现、不改变 manifest schema。Kit 审准推送及 exact CI 通过后才允许宿主升锁；是否实际实施由监督裁定。

| 层 | 共用或保留的具体内容 |
| --- | --- |
| 构建工具共用 | 按显式、有序相对路径集合复制 SP 已锁资产；固定 ZIP 时间戳 1980-01-01、0644 权限及 DEFLATE；计算静态文件 SHA-256；拒绝路径逃逸/符号链接/覆盖旧交付。宿主传入现有成员顺序、后缀集合与目的文件名，不按设备名分支。 |
| BCR 适配保留 | `configs/package_provider.py` 的产品构建、资源 bundle、BCRProviderService/BCRProfileTool、legacy SDK、hardware map/role-readiness 及 manifest 字段组装；`BCRProviderService/ProviderService.swift` 的参数/凭据、serial owner、observing/write 双门、回调顺序、HTTP 与 ready 输出。 |
| Compact 适配保留 | `configs/package_surface_{hardware,simulator}.py` 的两个可执行文件、hardware 根与 simulation 子目录、工具复制及 manifest 字段；`XTouchSurfaceHardware/HardwareMain.swift` 的显示专属输出词表、不可变 device-access disabled、私有 token/ready 文件独占 inode 生命周期、SIGINT/SIGTERM、HTTP 与 ready 输出。 |
| 诊断已共用部分 | SDK 的 `surface_control_diagnostics` 与 schema 已由 SP 锁提供，继续逐字节复制。两个包本地 metadata helper/验证入口仍保留各自兼容路径，不通过改默认 CLI 或返回形状来“统一”。 |

**消费方可见面保持：** 不新增或重命名命令行参数；保留 BCR 的环境兼容路径与匿名管道校验、两宿主 client-token JSON 的读取方式/冲突错误/FD 归属；不把 token 加到 argv、日志或包。BCR 仍输出 `event=provider.ready` 的现有对象；Compact 仍输出 `status=ready` 且 ready 文件清理只匹配自己创建的 inode。既有字段、编码器、发现调用、stdout/stderr 线路及退出语义原封保留，构建工具不重新编码这些输出。新进程的 PID/port/epoch 本来会变，不把不同运行的动态值当固定 golden；验证使用现有冻结静态发现及确定性注入用例，不改 JSON 排序来制造“字节相同”。

**交付布局保持：** BCR 的现有根文件与 legacy/test-only archive 名称不变；Compact 的硬件根、simulation/ 子目录及两套 test-support 名称不变。共同工具不出现在交付件中；只替换脚本内部重复操作。可执行文件和 host manifest 仍由宿主现有入口构造，依赖 revision 按真实新锁变化，不声称重建后二进制/manifest 全部哈希不变。对同一输入目录，ZIP 成员列表、顺序、metadata、解压字节和静态资产哈希必须与旧工具精确相同。

**分段验收及停点：** 先共享纯文件/ZIP 工具，保留旧实现在测试内仅作一次差异证明；完整比较正常/空集合/异常路径/两种 suffix 集合，复用两宿主原打包与源树外 checker/diagnostic 全部断言。先切 BCR、exact CI 绿后再切 Compact；各自切换签收即删该迁移 oracle。正常/失败/禁止覆盖的退出语义保留。若只能完成 BCR，则停在“共享工具已验+BCR已切，Compact仍原脚本”的可编译完整状态，不留二者混装的半个包。runtime 启动/服务形态统一仅留后续方案，须由监督另定允许 I/O 的明确平台层落点，不能靠扩大 Core 或 SP 的职责偷渡。
