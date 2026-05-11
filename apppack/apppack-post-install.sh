#!/bin/bash
# TaskManager 安装后脚本
# 注册 systemd 服务并启动守护进程
#
# 权限架构:
#   taskmanagerd - 以 root 权限运行的守护进程（通过 systemd 服务）
#   taskmanager  - 普通用户权限运行的 UI 客户端

# 不使用 set -e，因为某些命令（如 systemctl）可能失败但不影响整体安装
INSTALL_DIR="/opt/TaskManager"

echo "正在配置 TaskManager 任务管理器..."

# 1. 设置整个安装目录权限（所有用户可读可执行）
#    这样普通用户才能读取和执行 /opt/TaskManager/ 下的文件
chmod -R a+rX "${INSTALL_DIR}" 2>/dev/null || true

# 2. 设置 taskmanager 程序权限（所有用户可执行）
chmod 755 "${INSTALL_DIR}/taskmanager" 2>/dev/null || true

# 3. 设置 taskmanagerd 程序权限（root 可执行，其他用户只读）
chmod 755 "${INSTALL_DIR}/taskmanagerd" 2>/dev/null || true

# 4. 设置 AppRun 脚本权限（所有用户可执行）
chmod 755 "${INSTALL_DIR}/AppRun" 2>/dev/null || true

# 5. 安装 polkit 规则（允许普通用户通过 pkexec 启动守护进程时免密码）
if [ -f "${INSTALL_DIR}/usr/share/polkit-1/actions/com.cutefishos.taskmanager.policy" ]; then
    mkdir -p /usr/share/polkit-1/actions/
    cp "${INSTALL_DIR}/usr/share/polkit-1/actions/com.cutefishos.taskmanager.policy" \
       /usr/share/polkit-1/actions/com.cutefishos.taskmanager.policy
    chmod 644 /usr/share/polkit-1/actions/com.cutefishos.taskmanager.policy
    echo "  ✓ polkit 策略文件已安装"
fi

# 6. 复制 D-Bus 配置文件（允许所有用户通过 D-Bus 访问守护进程）
if [ -f "${INSTALL_DIR}/usr/share/dbus-1/system.d/com.cutefishos.TaskManagerDaemon.conf" ]; then
    mkdir -p /usr/share/dbus-1/system.d/
    cp "${INSTALL_DIR}/usr/share/dbus-1/system.d/com.cutefishos.TaskManagerDaemon.conf" \
       /usr/share/dbus-1/system.d/com.cutefishos.TaskManagerDaemon.conf
    chmod 644 /usr/share/dbus-1/system.d/com.cutefishos.TaskManagerDaemon.conf
    echo "  ✓ D-Bus 策略文件已安装"
fi

# 4. 注册 systemd 服务
if [ -f "${INSTALL_DIR}/usr/lib/systemd/system/taskmanagerd.service" ]; then
    mkdir -p /usr/lib/systemd/system/
    cp "${INSTALL_DIR}/usr/lib/systemd/system/taskmanagerd.service" \
       /usr/lib/systemd/system/taskmanagerd.service
    chmod 644 /usr/lib/systemd/system/taskmanagerd.service
    echo "  ✓ systemd 服务文件已安装"
fi

# 5. 清理安装器放到 root 用户目录下的图标和桌面文件
#    AppPack 安装器的 setupDesktopIntegration() 总是安装到当前用户目录
rm -f /root/.local/share/icons/TaskManager.svg
rm -f /root/.local/share/icons/TaskManager.png
rm -f /root/.local/share/applications/TaskManager.desktop
rm -f /root/Desktop/TaskManager.desktop

# 6. 安装桌面图标到系统目录（所有用户可见）
if [ -f "${INSTALL_DIR}/TaskManager.svg" ]; then
    mkdir -p /usr/share/icons/hicolor/scalable/apps/
    cp "${INSTALL_DIR}/TaskManager.svg" /usr/share/icons/hicolor/scalable/apps/TaskManager.svg
    chmod 644 /usr/share/icons/hicolor/scalable/apps/TaskManager.svg
    echo "  ✓ 系统图标已安装到 /usr/share/icons/hicolor/scalable/apps/"
fi

# 7. 安装 .desktop 文件到系统目录（所有用户可见）
if [ -f "${INSTALL_DIR}/TaskManager.desktop" ]; then
    mkdir -p /usr/share/applications/
    cp "${INSTALL_DIR}/TaskManager.desktop" /usr/share/applications/TaskManager.desktop
    chmod 644 /usr/share/applications/TaskManager.desktop
    echo "  ✓ 桌面入口文件已安装到 /usr/share/applications/"
fi

# 8. 更新图标缓存
if command -v gtk-update-icon-cache &>/dev/null; then
    gtk-update-icon-cache /usr/share/icons/hicolor/ 2>/dev/null || true
fi

# 9. 重新加载 systemd 配置
systemctl daemon-reload 2>/dev/null || true

# 10. 启用并启动守护进程
systemctl enable taskmanagerd 2>/dev/null || true
systemctl start taskmanagerd 2>/dev/null || true

# 11. 检查守护进程状态
if systemctl is-active --quiet taskmanagerd 2>/dev/null; then
    echo "  ✓ taskmanagerd 守护进程已启动"
else
    echo "  ! taskmanagerd 守护进程启动失败，请手动检查:"
    echo "    sudo systemctl status taskmanagerd"
fi

echo ""
echo "TaskManager 任务管理器安装完成！"
echo ""
echo "您可以通过以下方式启动："
echo "  1. 桌面菜单中找到 '任务管理器'"
echo "  2. 终端执行: taskmanager"
echo ""
echo "守护进程管理："
echo "  sudo systemctl status taskmanagerd    # 查看守护进程状态"
echo "  sudo systemctl restart taskmanagerd   # 重启守护进程"
echo "  sudo systemctl stop taskmanagerd      # 停止守护进程"
echo ""

exit 0
