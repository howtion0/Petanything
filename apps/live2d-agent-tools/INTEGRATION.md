# Live2D Agent Tools：获奖代码配套工具整理

来源是用户提供的`live2dagenttools-main.zip`，版本`1.4.2-v2`，与`projects/esp32/live2d-agent`并列保留。原ZIP、历史音频实验结果和原MCP宿主配置在`.local`；摘要见`provenance/live2d-agent-tools.json`。

实际包含TypeScript protocol、interaction-core、mock与Linux BlueZ transport、CLI与Web；Electron和Android是独立壳。MCP/server.js是本地工具服务，TALKMCP另提供TTS到MQTT/BLE的语音服务。README中后续平台transport计划不作为已实现能力。

安装根锁定依赖：`npm ci --ignore-scripts`。`npm run build`与`npm run typecheck`只覆盖原定义的TS目标，不构建Android或下载Electron。MCP服务可做初始化／工具列表的本地协议检查；`npm run mcp:test`会查网络、串口并可能启动broker，不属于默认无设备检查。原默认IP、MAC、Linux音频路径属于旧环境，实际连接前使用自己的profile；本轮不连接设备或调用TTS计费服务。

原`.mcp.json`作为本地参考，未安装到当前AI宿主或执行。`TALKMCP/.env.example`保留配置说明。已有脚本和文档作为源码材料，不触发自动发送音频、改系统或更新设备。

2026-11-09 发布检查：联网文档中残留的 Wi-Fi 密码示例统一替换为 `SET_LOCALLY`；配置自己的凭据后再连接，原 ZIP 与 provenance 摘要保持不变。
