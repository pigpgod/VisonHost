# ============================================================
# OpenCV 配置（集中管理，主 .pro 只需 include 这一行）
# 版本：OpenCV 4.10.0 官方预编译包（vc16 / x64）
# 路径：D:/opencv/opencv/build
#
# 【知识点】
#   1. 用 world 库：opencv_world4100.lib 一个顶所有模块，链接简单
#   2. INCLUDEPATH 用引号包裹（路径可能含空格）
#   3. DLL 运行时需要被找到：开发期可把 bin 加 PATH，
#      发布时把 dll 拷到 exe 同目录（阶段 8 部署详解）
# ============================================================

OPENCV_ROOT = D:/opencv/opencv/build

INCLUDEPATH += "$$OPENCV_ROOT/include"

# 【MSVC 链接配置】Release 用 opencv_world4100.lib，Debug 用带 d 后缀的
CONFIG(debug, debug|release) {
    LIBS += -L"$$OPENCV_ROOT/x64/vc16/lib" -lopencv_world4100d
} else {
    LIBS += -L"$$OPENCV_ROOT/x64/vc16/lib" -lopencv_world4100
}

# ------------------------------------------------------------
# 【自动部署 DLL】编译链接完成后，qmake 自动生成拷贝命令
# 行业实践：把"手动复制 DLL"这一步写进构建系统，杜绝忘拷/拷错版本
# DESTDIR = exe 输出目录；QMAKE_POST_LINK = 链接后执行的命令
# ------------------------------------------------------------
CONFIG(debug, debug|release) {
    OPENCV_DLL = opencv_world4100d.dll      # Debug 版带 d 后缀
} else {
    OPENCV_DLL = opencv_world4100.dll       # Release 版
}

# copy /Y: 覆盖已有文件不提示；两条命令之间用换行分隔，否则会被拼成一条
# 【知识点】$$DESTDIR 在 .pri 被 include 时还未定义，用 $$OUT_PWD 拼出输出目录
win32 {
    CONFIG(debug, debug|release) {
        DEPLOY_DIR = $$OUT_PWD/debug
    } else {
        DEPLOY_DIR = $$OUT_PWD/release
    }
    QMAKE_POST_LINK += cmd /c copy /Y "$$shell_path($$OPENCV_ROOT/x64/vc16/bin/$$OPENCV_DLL)" "$$shell_path($$DEPLOY_DIR)"$$escape_expand(\\n\\t)
    QMAKE_POST_LINK += cmd /c copy /Y "$$shell_path($$OPENCV_ROOT/x64/vc16/bin/opencv_videoio_ffmpeg4100_64.dll)" "$$shell_path($$DEPLOY_DIR)"$$escape_expand(\\n\\t)
    QMAKE_POST_LINK += cmd /c copy /Y "$$shell_path($$OPENCV_ROOT/x64/vc16/bin/opencv_videoio_msmf4100_64.dll)" "$$shell_path($$DEPLOY_DIR)"
}
