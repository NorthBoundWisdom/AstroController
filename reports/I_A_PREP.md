# I-A 只读收尾与交付库存独立核对

日期：2026-11-16。范围仅SurfacePlugins身份/精确CI、deliveries只读库存及F完整性、现有只读自检入口。未改任何产品/依赖/CI结构/INDEX/交付目录，未重建F/H、未开真实设备或硬件测试opt-in、未启动宿主server；未跑源码全量或重复H测试。未操作其它仓库git，未写Pipe/REVIEW/ACCEPTANCE_DAY/TODO，未提交/推送/tag/Release。所有原件在 `build/i/a/`。

## 1. 共享仓库身份与CI

- 开工与结束均完整执行并等待 `git fetch origin` 结束；main HEAD=origin/main=`83247ee4a70ed9e366e8653137e5f762144b294d`，ahead/behind=`0	0`，status为空。无需ff-only，未执行merge/rebase。H结束后的新增提交0，故无他人新增文件范围可判、无CI改动需修。共享相同HEAD不替代两宿主的各自检查。
- 原始身份 `shared-final-state.json`；H后范围命令输出 `shared-new-commit-scopes.log` 为空。

实际命令（cwd SurfacePlugins）：

```sh
git status --short
git fetch origin
git rev-parse HEAD origin/main
git rev-list --left-right --count HEAD...origin/main
git branch --show-current
git log 83247ee4a70ed9e366e8653137e5f762144b294d..origin/main --format="%H %s" --name-only
gh run list --commit 83247ee4a70ed9e366e8653137e5f762144b294d --limit 30 --json databaseId,headSha,name,status,conclusion,createdAt,updatedAt,startedAt,url,event
gh run view 43816966861 --json databaseId,headSha,status,conclusion,createdAt,startedAt,updatedAt,jobs,url
```

精确SHA只有1个查询到的workflow run；GitHub原件 `shared-ci-runs.json`、`shared-ci-run-43816966861.json`，按服务端起止时间算完整耗时 `shared-ci-summary.json`。没有只报测试步骤耗时、没有重跑CI。

| 层级 | ID | 结论 | 完整起止UTC | 耗时秒 |
|---|---|---|---|---|
| Swift push run | 43816966861 | success | 2026-11-16T06:28:21Z → 2026-11-16T06:29:40Z | 79.0 |
| linux job | 133131113789 | success | 2026-11-16T06:28:23Z → 2026-11-16T06:29:40Z | 77.0 |
| macos job | 133131113903 | success | 2026-11-16T06:28:23Z → 2026-11-16T06:28:59Z | 36.0 |

## 2. 库存与21份manifest

INDEX SHA256：`9cdf772ad9807661dca0d7f9206423d1375465f3c27c9f461d11467d8260e563`。INDEX 21项、磁盘21目录、path无重复、无missing/unindexed目录。顶层隐藏条目0，唯一非目录为INDEX.json。历史库存分类由本次用途说明，未改INDEX字段。所有21份manifest SHA、source_commit、surface_plugins_revision均与INDEX一致，原始逐项结果 `inventory-manifests.json`。

| 目录 | 分类 | manifest SHA256 |
|---|---|---|
| `bcr2000-surface-1.3-06952e0` | 其它历史库存 | `2f685825715f408c24910163d56a14b0c17f01cd3e071139cf4be11eda53b456` |
| `bcr2000-surface-1.3-09003b1` | H中间历史阶段 | `5a5640827a3d2f77fa5aaa590b2958e17433f0edca6df78c49075b55a51e67b3` |
| `bcr2000-surface-1.3-1e21f85` | 其它历史库存 | `79e2a99ca0073a955bd07f8a07da9963e900995d2168a03988394e8271333b78` |
| `bcr2000-surface-1.3-28a71b5` | 其它历史库存 | `0a030130278bc88e6df99616eb2de294678aacf6e5496ac49aeb45b1a834b5ca` |
| `bcr2000-surface-1.3-44dca54` | H中间历史阶段 | `3816c660a67c3138178cb765ba512433648d2be89c71cd17c79c8b1de3a813cc` |
| `bcr2000-surface-1.3-9101291` | 其它历史库存 | `66b126a227eb72296f2cd2a9ad1ce9ebc7bfeba8285dcbc4772d2f3bf2d1ca6c` |
| `bcr2000-surface-1.3-99d72ee` | F已被最终件替代的检查候选 | `f096e5d96601701e3a58e09f508af4cda641121bec70b8b251d3db954b066ae9` |
| `bcr2000-surface-1.3-be3d29f` | H最终（仅可选面板演示） | `ba77580cd5276d680454ce8852c03b2b836bf4afc3c186b96c86d5d2098527bb` |
| `bcr2000-surface-1.3-bfa1151` | 其它历史库存 | `43994d17e848a22a701954c875dae9de332d3e7273a51987ca7cf3d0a9dd4c16` |
| `bcr2000-surface-1.3-d8e15a4` | 已发布历史件 | `bc8a3807b88f387906cac5c53410145c742e6cc21fe01bcb1959a3a9dafaef6f` |
| `bcr2000-surface-1.3-e6152d7` | F最终（明天主验收） | `6732f0a2ba7cffee40b1fc2bbede0124951eba27c8cb14b5f7e4feaf53930da5` |
| `bcr2000-surface-1.3-ec489c0` | 其它历史库存 | `d0fea2e2464f0a50ed9a34151435e99faefb152c09f35b3a4e6887ec88dc6f6e` |
| `xtouch-surface-1.4-1fc23c5` | F最终（明天主验收） | `dc557b60b3f725b2d42fbeef3063ad5b417e2f65c047a1c1dbc6eb0ad9c342a7` |
| `xtouch-surface-1.4-4796b37` | H最终（仅可选面板演示） | `397e068fadce4ba9737d64b83190ca5648922444f110ed86b7077c41394e9d27` |
| `xtouch-surface-1.4-4f6b6ce` | 其它历史库存 | `d57c4c0f9abc093f5a842b93ca4367b36c1ff81a5b8512b15b5486eef3df04f1` |
| `xtouch-surface-1.4-58b6dce` | 其它历史库存 | `98b1e26608043148cf5e029730d07e8955d76f4f396bb6e53449986e8bea7e2b` |
| `xtouch-surface-1.4-62c7ac2` | 其它历史库存 | `f3014f813188dc9d36b60d36212030d85d14d8653f307b19e6309a0017a6fb06` |
| `xtouch-surface-1.3-83f6c2b` | 已发布历史件 | `ef9b86fb5659edc6b21da23ce15dfcf723d6ebf89a832a663a6d0ebb8965b044` |
| `xtouch-surface-1.4-880753d` | 其它历史库存 | `2915be89c057ef8c13972d1b61ede0313510a9e83fab1aa3c422896f6c51dac6` |
| `xtouch-surface-1.3-9530a46` | 其它历史库存 | `787928c53d3481d427a88b7e1ea278d91759c74700ad7e94f034753e968899f7` |
| `xtouch-surface-1.4-f825530` | F已被最终件替代的检查候选 | `cfa75fa7aa5eb07cace963d42c6a316ab46f22d755b0b984d2c79acdc959a392` |

分类数量：F最终2、H最终2、H中间阶段2、F被替代候选2、已发布历史2、其它历史11。明天只用F最终两件；H最终仅可选status-panel demo，H 09003b1/44dca54均保作历史。F冻结manifest里的local-unpushed-candidate、source_origin_main等描述构建时状态，不是本次实时远端状态；原样保留不是hash不符。

## 3. F逐文件、ZIP、SDK和可执行

B F顶manifest覆盖78个payload、磁盘共79文件（manifest自身由INDEX的固定hash覆盖）；X F覆盖53个payload、磁盘54文件。两F共133磁盘文件，未覆盖payload0；B顶/副/候选manifest共161次文件hash比较，X顶/嵌套模拟manifest共81次，242次全部相同（含重复覆盖，不能当作242个唯一文件）。所有顶层/嵌套引用相对路径均拒绝绝对路径/父目录越界。`F-final-full-integrity.json`保存逐文件expected/actual hash，不只保存汇总。

| F包 | 文件 | SHA覆盖 | 未覆盖 |
|---|---:|---:|---:|
| `bcr2000-surface-1.3-e6152d7` | 79 | 78+manifest自身 | 0 |
| `xtouch-surface-1.4-1fc23c5` | 54 | 53+manifest自身 | 0 |

7个ZIP全部CRC通过、无重复成员、无越界路径，所有Python成员都可AST解析；runtime SDK排除surface_control_testing，fake support保在独立test-only ZIP。ZIP内能对应供应方source hash的成员全部逐项匹配manifest，不修改压缩包。

| ZIP | 成员数 | Python源码语法检查 | 对应供应方hash检查数 |
|---|---:|---:|---:|
| `bcr2000-surface-1.3-e6152d7/TEST-ONLY-surface-control-testing-1.4.0.zip` | 3 | 2 | 3 |
| `bcr2000-surface-1.3-e6152d7/bcr-provider-sdk-1.0.0.zip` | 1 | 1 | 0 |
| `bcr2000-surface-1.3-e6152d7/surface-control-sdk-1.4.0.zip` | 6 | 5 | 6 |
| `xtouch-surface-1.4-1fc23c5/simulation/surface-control-sdk-1.4.0.zip` | 6 | 5 | 6 |
| `xtouch-surface-1.4-1fc23c5/simulation/surface-control-test-support-1.4.0.zip` | 3 | 2 | 3 |
| `xtouch-surface-1.4-1fc23c5/surface-control-sdk-1.4.0.zip` | 6 | 5 | 6 |
| `xtouch-surface-1.4-1fc23c5/surface-control-test-support-1.4.0.zip` | 3 | 2 | 3 |

独立临时cwd中以每份F顶层SDK ZIP为唯一PYTHONPATH，`python3 -B`导入runtime/checker/diagnostics，三模块__file__均确在该ZIP，SDK版本均1.4.0；B provider SDK同样独立导入并确为1.0.0。精确命令/环境/返回内容 `sdk-zip-imports.json`、`provider-sdk-import.json`。没有从开发源码借模块，没有生成包内__pycache__。

| 可执行 | mode | size bytes | SHA256 |
|---|---|---:|---|
| `bcr2000-surface-1.3-e6152d7/BCRProviderService` | 0o755 | 5711072 | `d33a83e37032d17a056b50271a33eb73177f04f1082a6fbfab19588a79f1fc10` |
| `bcr2000-surface-1.3-e6152d7/BCRProfileTool` | 0o755 | 2771456 | `c5de81f3002c2c2b3c6717f1b20a11e5629c9380765f5e1104e615d650b14023` |
| `xtouch-surface-1.4-1fc23c5/XTouchSurfaceHardware` | 0o755 | 3784984 | `bf47bed91d8a65dc2f166acf6fd3aa379bcfeff23e947e6f88ca4953da41edba` |
| `xtouch-surface-1.4-1fc23c5/simulation/XTouchSurfaceSimulator` | 0o755 | 3737192 | `b285c8458ac54b553887a21360548416d26edd2d1545b27ee1d8ce5ddf9bf346` |

四个原可执行均file识别为Mach-O 64-bit arm64、执行权限755，otool -L可读取依赖；又以如下只读入口实际加载。完整argv、returncode、stdout/stderr路径 `binary-static-checks.json`，8份file/otool原输出 `binary-*-*.log`。没有启动需设备的默认服务模式。

```sh
W=/Users/ethan/Documents/AstroController
B_F="$W/deliveries/bcr2000-surface-1.3-e6152d7"
X_F="$W/deliveries/xtouch-surface-1.4-1fc23c5"
"$B_F/BCRProviderService" --describe-surface
"$B_F/BCRProfileTool" --check-hardware-roles "$B_F/hardware-map.json" "$B_F/role-readiness-request.json" --hardware-output write --allow-surface-feedback
"$X_F/simulation/XTouchSurfaceSimulator" --describe
python3 -B "$X_F/verify_hardware_delivery.py" "$X_F"
```

结果：B simulation describe exit0；B ProfileTool默认四角色readiness **按协议exit3/ready:false/hardware_qualified:false**，原因是默认按钮visualizationOnly/无momentary/feedback资格。这是预期准备拒绝，不是文件损坏或实机判定；该tool只在engine副本上检查，write/display参数只是声明条件，未创建MIDI设备或授予实际写权限。X simulation describe exit0；包内static hardware verifier实际5pass/0fail，hardware_connected=false/http_exercised=false/feedback_sent=0。此命令 --describe 不开MIDI，脚本清掉硬件测试环境变量。A未开test opt-in。

审计后再次执行 `python3 -B build/i/a/recheck_integrity.py`，实际输出INDEX21/F文件133全部原样：`after-readonly-checks-integrity.log`。该ignored脚本仅本次证据复算，不是新增产品工具、未交付给用户作为产品依赖。INDEX、全部登记manifest、两F payload/ZIP均未被本次检查改动；H范围仅登记manifest复算，不冒称H全payload也完成同样检查。

## 4. 现有只读自检入口与真实进程阻塞

可供根操作单复用的已有入口：

- 两F共有SDK ReadOnlyClient/capture/verify库只读discover/snapshot/events；offline `surface_control_diagnostics verify --capture ... --report ...`不连网络/设备。
- B包现有 `diagnostics/verify_provider_catalogue.py --url ... --provider-id ... --token-stdin`只tools/list；应使用owner凭据和匹配启动能力flags，F次级目录行为不能套用H新语义。
- B包 `BCRProfileTool --check-hardware-roles`、`--verify-hardware-candidate`都是既有离线核对；F默认拒绝与显式candidate软件就绪不等于在场资格。
- B包 `diagnostics/f_candidate_probe.py`的snapshot/edges/raw-edges只读，私有stdin pipe；display动作属于发送，A未执行。
- X包 `verify_hardware_delivery.py`是包内既有static/describe-only工具；`verify_simulation_delivery.py`与`verify_hardware_http.py`是已有软件演练工具（后者永久device-access-disabled），根/B/C按操作单演练，A本次不重复运行它们。
- F conformance CLI和diagnostics capture CLI参数仍叫--token-file；磁盘token文件示例不应照抄。实现为Path.read_text，已有owner launcher可传继承匿名pipe的/dev/fd/N或用现有库API保持token在内存，FD继承/EOF须由实际照单演练确认，不要求修改F。A未落地凭据。

端口/进程只读命令（不取argv，避免把凭据或无关参数写日志）：

```sh
ps -axo pid=,comm=
lsof -nP -a -iTCP:18787 -sTCP:LISTEN -Fpcn
lsof -nP -a -iTCP:18788 -sTCP:LISTEN -Fpcn
```

实际18787与18788均exit1、无listener、stderr空；只是两个示例固定端口检查。若宿主使用--port 0，由OS分配，从ready取实际端口/实例/URL，不能据端口出现认就绪，也不从这两端口空闲推断所有环境就绪。

**进程前检当前不通过“已无其它控制台应用”条件**：ps仅按可执行名过滤看见PID63504 BCRAgentConsole，OS comm给出的路径位于旧检出 `/Users/ethan/Documents/BCR2000Dev/build/app/BCRAgentConsole.app/Contents/MacOS/BCRAgentConsole`。A没有读取该旧检出的文件、没有关闭或kill它；只是读取OS进程元数据。明天接设备前须操作者退出该GUI并复查。同名进程检查不能证明任意第三方DAW/编辑器都未占MIDI，仍须执行现有“一台设备一个写入者”的关闭应用步骤。原件 `process-port-preflight.json`。

## 5. 交接边界

本项就绪：共享main/远端clean一致、最新精确CI双job成功、21库存manifest一致、两F133文件/ZIP/SDK/四可执行只读入口通过。唯一当前实际前检阻塞是上述旧GUI仍开；未擅自停止他人进程。F默认readiness拒绝、候选尚未经在场验证、CC12与X-Touch需手动回A层等事实仍由根当天操作单说明；本报告不作实机资格。H既有六个失败格、内核抽取、慢读界限、GUI演示限制均未修。

A未改任何源码、INDEX或交付文件；无新commit、无push、无tag/Release、无新CI运行。完整演练与Pipe只读对接由根/B/C负责，A没有替它们写文件或代验。
