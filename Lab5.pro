TEMPLATE = subdirs
CONFIG += ordered

SUBDIRS = ChatServer \
          ChatClient

# 指定构建顺序：先Server后Client
ChatServer.depends =
ChatClient.depends = ChatServer
