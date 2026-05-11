#!/bin/bash
# TaskManager 预安装脚本
# 检查安装环境

set -e

echo "准备安装 TaskManager 任务管理器..."

# 检查是否以 root 权限运行
if [ "$(id -u)" -ne 0 ]; then
    echo "错误: 安装 TaskManager 需要 root 权限"
    echo "请使用 sudo 运行安装命令"
    exit 1
fi

# 检查 systemd 是否可用
if ! command -v systemctl &>/dev/null; then
    echo "警告: 未找到 systemctl，守护进程将无法自动注册为系统服务"
    echo "您需要手动启动 taskmanagerd 守护进程"
fi

# 如果之前已安装，先停止旧版守护进程
if systemctl is-active --quiet taskmanagerd 2>/dev/null; then
    echo "正在停止旧版 taskmanagerd 守护进程..."
    systemctl stop taskmanagerd 2>/dev/null || true
fi

exit 0
