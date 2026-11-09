# 视觉能力

[OpenMV 剥离版](openmv/INTEGRATION.md) 单独维护图像算法、C 文件输入和 Python 最小接口。它与宠物渲染后端并列，尚未与宠物交互接通。

现有范围是宿主离线图像检测；RV1106 摄像头与板端链路仍是原项目计划。构建入口：`./petanything build openmv-minimal`。当前平台限制见集成说明。
