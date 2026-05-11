#!/bin/bash
#
# TaskManager 构建脚本
# 用法: ./build.sh <command> [options]
#
# 命令:
#   build        构建任务管理器程序
#   package      打包为 .apppack 安装包
#   clean        清除编译生成物
#   help         显示此帮助信息
#
set -e

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

PROJECT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="${PROJECT_DIR}/build"
APPPACK_DIR="${PROJECT_DIR}/apppack"
OUTPUT_DIR="${PROJECT_DIR}/output"

APP_NAME="TaskManager"
APP_VERSION="1.0.0"

# AppPack 工具链路径
APPPACK_PROJECT_DIR="$(cd "${PROJECT_DIR}/../apppack" && pwd)"
APPPACK_BUILDER="${APPPACK_PROJECT_DIR}/build/app-builder"

# ============================================================
# 显示帮助信息
# ============================================================
show_help() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  TaskManager 构建脚本${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo ""
    echo "用法: ./build.sh <command> [options]"
    echo ""
    echo "命令:"
    echo "  build        构建任务管理器程序"
    echo "  package      打包为 .apppack 安装包"
    echo "  clean        清除编译生成物"
    echo "  help         显示此帮助信息"
    echo ""
    echo "选项:"
    echo "  --output=<文件>  在 package 命令中指定输出路径"
    echo ""
    echo "示例:"
    echo "  ./build.sh build              # 构建任务管理器"
    echo "  ./build.sh package            # 打包为安装包"
    echo "  ./build.sh clean              # 清理构建产物"
    echo ""
}

# ============================================================
# 检查构建环境
# ============================================================
check_environment() {
    echo -e "${YELLOW}[检查] 构建环境...${NC}"
    MISSING_TOOLS=""

    check_tool() {
        if ! command -v "$1" &> /dev/null; then
            MISSING_TOOLS="$MISSING_TOOLS $1"
        fi
    }

    check_tool cmake
    check_tool g++

    if [ -n "$MISSING_TOOLS" ]; then
        echo -e "${RED}错误: 缺少以下工具:${NC}"
        for tool in $MISSING_TOOLS; do
            echo "  - $tool"
        done
        echo ""
        echo "请安装缺失的工具，例如:"
        echo "  sudo apt-get install cmake g++ qt6-base-dev qt6-declarative-dev"
        exit 1
    fi

    # 检查 AppPack 工具链
    if [ ! -f "${APPPACK_BUILDER}" ]; then
        echo -e "${YELLOW}  提示: AppPack 工具链未构建，将自动构建...${NC}"
        cd "${APPPACK_PROJECT_DIR}"
        bash build.sh build --no-example
        cd "${PROJECT_DIR}"
    fi

    if [ ! -f "${APPPACK_BUILDER}" ]; then
        echo -e "${RED}错误: AppPack 工具链构建失败${NC}"
        echo "请先构建 AppPack 工具链:"
        echo "  cd ${APPPACK_PROJECT_DIR}"
        echo "  ./build.sh build"
        exit 1
    fi

    echo -e "${GREEN}  ✓ 构建环境检查通过${NC}"
    echo ""
}

# ============================================================
# 构建命令 (build)
# ============================================================
cmd_build() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  TaskManager 构建${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo ""

    check_environment

    # 创建构建目录
    mkdir -p "${BUILD_DIR}"

    # 编译 C++ 程序
    echo -e "${YELLOW}[编译] 构建任务管理器...${NC}"
    cd "${BUILD_DIR}"
    cmake "${PROJECT_DIR}" -DCMAKE_BUILD_TYPE=Release 2>&1 | tail -3
    make -j$(nproc) 2>&1
    echo -e "${GREEN}  ✓ 任务管理器编译完成${NC}"
    cd "${PROJECT_DIR}"

    echo -e "${BLUE}========================================${NC}"
    echo -e "${GREEN}  TaskManager 构建完成!${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo ""
    echo "构建产物:"
    echo "  ${BUILD_DIR}/bin/taskmanager     - 任务管理器程序"
    echo ""
    echo "下一步:"
    echo "  ./build.sh package    # 打包为 .apppack 安装包"
    echo ""
}

# ============================================================
# 打包为 .apppack 安装包
# ============================================================
cmd_package() {
    local output_path="$1"

    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}  打包 TaskManager${NC}"
    echo -e "${BLUE}========================================${NC}"
    echo ""

    # 确保已构建
    if [ ! -f "${BUILD_DIR}/bin/taskmanager" ]; then
        echo -e "${YELLOW}程序尚未构建，先执行构建...${NC}"
        cmd_build
    fi

    # 准备打包文件：将构建产物复制到 apppack 目录
    echo -e "${YELLOW}[打包] 准备打包文件...${NC}"
    cp "${BUILD_DIR}/bin/taskmanager" "${APPPACK_DIR}/"
    cp "${BUILD_DIR}/bin/taskmanagerd" "${APPPACK_DIR}/"

    echo -e "${GREEN}  ✓ 打包文件准备完成${NC}"

    # 打包
    echo -e "${YELLOW}[打包] 构建 AppPack 安装包...${NC}"

    if [ -n "$output_path" ]; then
        "${APPPACK_BUILDER}" --appdir="${APPPACK_DIR}" --output="${output_path}" --bundle-deps
    else
        mkdir -p "${OUTPUT_DIR}"
        "${APPPACK_BUILDER}" --appdir="${APPPACK_DIR}" --output="${OUTPUT_DIR}/${APP_NAME}-v${APP_VERSION}.apppack" --bundle-deps
        # 创建最新版本链接
        cp "${OUTPUT_DIR}/${APP_NAME}-v${APP_VERSION}.apppack" "${OUTPUT_DIR}/${APP_NAME}.apppack"
    fi

    # 清理临时复制到 apppack 的文件
    rm -f "${APPPACK_DIR}/taskmanager"
    rm -f "${APPPACK_DIR}/taskmanagerd"
    echo ""

    echo -e "${GREEN}  ✓ TaskManager 打包完成!${NC}"
    echo ""
    echo "构建产物:"
    echo "  ${OUTPUT_DIR}/${APP_NAME}-v${APP_VERSION}.apppack  - 安装包"
    echo "  ${OUTPUT_DIR}/${APP_NAME}.apppack                 - 最新版本链接"
    echo ""
    echo "安装方法:"
    echo "  sudo ./${APP_NAME}.apppack --install"
    echo ""
    echo "安装后使用:"
    echo "  taskmanager          # 启动任务管理器"
    echo "  # 或从桌面菜单启动"
    echo ""
}

# ============================================================
# 清除编译生成物
# ============================================================
cmd_clean() {
    echo -e "${YELLOW}[清理] 清除编译生成物...${NC}"

    # 删除 output 目录
    if [ -d "${OUTPUT_DIR}" ]; then
        rm -rf "${OUTPUT_DIR}"
        echo -e "${GREEN}  ✓ 已删除 output 目录${NC}"
    fi

    # 删除 build 目录
    if [ -d "${BUILD_DIR}" ]; then
        rm -rf "${BUILD_DIR}"
        echo -e "${GREEN}  ✓ 已删除 build 目录${NC}"
    fi

    # 删除生成的 .apppack 文件
    find "${PROJECT_DIR}" -name "*.apppack" -not -path "*/build/*" -exec rm -f {} \; 2>/dev/null || true

    echo ""
    echo -e "${GREEN}  ✓ 清理完成${NC}"
    echo ""
}

# ============================================================
# 主入口
# ============================================================
main() {
    if [ $# -lt 1 ]; then
        show_help
        exit 0
    fi

    local command="$1"
    shift

    case "$command" in
        build)
            cmd_build
            ;;

        package)
            local output_path=""
            for arg in "$@"; do
                case "$arg" in
                    --output=*) output_path="${arg#*=}" ;;
                    --help|-h) show_help; exit 0 ;;
                esac
            done
            cmd_package "$output_path"
            ;;

        clean)
            cmd_clean
            ;;

        help|--help|-h)
            show_help
            ;;

        *)
            echo -e "${RED}错误: 未知命令 '$command'${NC}"
            echo ""
            show_help
            exit 1
            ;;
    esac
}

main "$@"
