#ifndef FLUENT_H
#define FLUENT_H

#include <QWidget>
#include <QMap>
#include <QPushButton>

#ifdef Q_OS_WIN
#include <windows.h>
#include <windowsx.h>
#undef DocumentProperties

enum WindowCompositionAttribute { WCA_ACCENT_POLICY = 19 };
enum AccentState { ACCENT_ENABLE_ACRYLICBLURBEHIND = 4 };

struct AccentPolicy {
    AccentState accentState;
    int accentFlags;
    int gradientColor;
    int animationId;
};

struct WindowCompositionAttributeData {
    WindowCompositionAttribute attribute;
    void* pData;
    int dataSize;
};

typedef BOOL(WINAPI* pfnSetWindowCompositionAttribute)(HWND, WindowCompositionAttributeData*);
#endif

void applyFluent(QWidget *window, QWidget *windowTitle, QColor tintColor, QMap<QString, QPushButton*> controlButtons);
bool nativeEventProxy(QWidget *window, int headerHeight, const QByteArray &eventType, void *message, qintptr *result);

#endif // FLUENT_H
