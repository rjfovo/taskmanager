#!/bin/bash
# TaskManager 卸载后脚本
# 清理 systemd 服务、D-Bus 配置、图标和桌面文件

set -e

echo "正在清理 TaskManager 任务管理器..."

# 1. 停止并禁用守护进程
if command -v systemctl &>/dev/null; then
    echo "正在停止 taskmanagerd 守护进程..."
    systemctl stop taskmanagerd 2>/dev/null || true
    systemctl disable taskmanagerd 2>/dev/null || true
    echo "  ✓ taskmanagerd 守护进程已停止并禁用"
fi

# 2. 删除 systemd 服务文件
if [ -f /usr/lib/systemd/system/taskmanagerd.service ]; then
    rm -f /usr/lib/systemd/system/taskmanagerd.service
    echo "  ✓ systemd 服务文件已删除"
fi

# 3. 删除 D-Bus 策略文件
if [ -f /usr/share/dbus-1/system.d/com.cutefishos.TaskManagerDaemon.conf ]; then
    rm -f /usr/share/dbus-1/system.d/com.cutefishos.TaskManagerDaemon.conf
    echo "  ✓ D-Bus 策略文件已删除"
fi

# 4. 删除系统图标
if [ -f /usr/share/icons/hicolor/scalable/apps/TaskManager.svg ]; then
    rm -f /usr/share/icons/hicolor/scalable/apps/TaskManager.svg
    echo "  ✓ 系统图标已删除"
fi

# 5. 删除桌面入口文件
if [ -f /usr/share/applications/TaskManager.desktop ]; then
    rm -f /usr/share/applications/TaskManager.desktop
    echo "  ✓ 桌面入口文件已删除"
fi

# 6. 更新图标缓存
if command -v gtk-update-icon-cache &>/dev/null; then
    gtk-update-icon-cache /usr/share/icons/hicolor/ 2>/dev/null || true
fi

# 7. 重新加载 systemd 配置
systemctl daemon-reload 2>/dev/null || true

echo ""
echo "TaskManager 任务管理器已卸载。"
echo ""

exit 0
