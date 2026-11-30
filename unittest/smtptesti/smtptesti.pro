QT += testlib network
QT -= gui

CONFIG += qt console warn_on depend_includepath testcase
CONFIG -= app_bundle

TEMPLATE = app

INCLUDEPATH += $$PWD/../../kitsas
VPATH += $$PWD/../../kitsas

SOURCES +=  tst_smtptesti.cpp \
    smtpclient/emailaddress.cpp \
    smtpclient/mimeattachment.cpp \
    smtpclient/mimebase64encoder.cpp \
    smtpclient/mimebase64formatter.cpp \
    smtpclient/mimebytearrayattachment.cpp \
    smtpclient/mimecontentencoder.cpp \
    smtpclient/mimecontentformatter.cpp \
    smtpclient/mimefile.cpp \
    smtpclient/mimehtml.cpp \
    smtpclient/mimeinlinefile.cpp \
    smtpclient/mimemessage.cpp \
    smtpclient/mimemultipart.cpp \
    smtpclient/mimepart.cpp \
    smtpclient/mimeqpencoder.cpp \
    smtpclient/mimeqpformatter.cpp \
    smtpclient/mimetext.cpp \
    smtpclient/quotedprintable.cpp \
    smtpclient/smtpclient.cpp

HEADERS += \
    smtpclient/emailaddress.h \
    smtpclient/mimeattachment.h \
    smtpclient/mimebase64encoder.h \
    smtpclient/mimebase64formatter.h \
    smtpclient/mimebytearrayattachment.h \
    smtpclient/mimecontentencoder.h \
    smtpclient/mimecontentformatter.h \
    smtpclient/mimefile.h \
    smtpclient/mimehtml.h \
    smtpclient/mimeinlinefile.h \
    smtpclient/mimemessage.h \
    smtpclient/mimemultipart.h \
    smtpclient/mimepart.h \
    smtpclient/mimeqpencoder.h \
    smtpclient/mimeqpformatter.h \
    smtpclient/mimetext.h \
    smtpclient/quotedprintable.h \
    smtpclient/smtpclient.h
