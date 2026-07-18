#include "fluent.h"
#include <QLayout>

void applyFluent(QWidget *window, QWidget *windowTitle, QColor tintColor, QMap<QString, QPushButton*> controlButtons){
#ifdef Q_OS_WIN
    window->setAttribute(Qt::WA_TranslucentBackground);
    window->setWindowFlags(window->windowFlags() | Qt::CustomizeWindowHint);

    if (window->isAncestorOf(window->window())) {
        window->createWinId();
    }

    if (windowTitle && windowTitle->layout()) {
        windowTitle->layout()->setSpacing(0);
    }

    window->setStyleSheet(
        "QMainWindow, QDialog, #scrollArea { background: transparent; }"
        "QWidget#windowTitle>QPushButton { width: 48px; height: 32px; border-radius: 0; padding: 0; margin: 0; }"
        "QWidget#closeWindowButton:hover { background: #E81123; }"
        "QWidget#maximizeWindowButton:hover, QWidget#minimizeWindowButton:hover { background: rgba(255, 255, 255, 0.1); }"
    );

    HWND hwnd = (HWND)window->winId();
    HMODULE hUser = GetModuleHandleW(L"user32.dll");
    if (hUser) {
        auto SetWindowCompositionAttribute = (pfnSetWindowCompositionAttribute)GetProcAddress(hUser, "SetWindowCompositionAttribute");
        if (SetWindowCompositionAttribute) {
            unsigned int color = (tintColor.alpha() << 24) | (tintColor.blue() << 16) | (tintColor.green() << 8) | tintColor.red();
            AccentPolicy policy = { ACCENT_ENABLE_ACRYLICBLURBEHIND, 2, static_cast<int>(color), 0 };
            WindowCompositionAttributeData data = { WCA_ACCENT_POLICY, &policy, sizeof(policy) };
            SetWindowCompositionAttribute(hwnd, &data);
        }
    }

    QFont fluentFont("Segoe Fluent Icons");
    if (!fluentFont.exactMatch()) fluentFont.setFamily("Segoe MDL2 Assets");
    fluentFont.setPixelSize(10);

    QMap<QString, QString> controlButtonsIcons = {
        {"minimize", "\uE921"},
        {"maximize", "\uE922"},
        {"close", "\uE8BB"}
    };

    for(auto [key, value] : controlButtons.asKeyValueRange()){
        value->setFont(fluentFont);
        value->setText(controlButtonsIcons[key]);
    }
#elif defined(Q_OS_LINUX)
    window->setStyleSheet(QString("background-color: rgba(%1, %2, %3, %4);").arg(tintColor.red()).arg(tintColor.green()).arg(tintColor.blue()).arg(tintColor.alpha()/255));
#endif
}

[[nodiscard]] bool nativeEventProxy(QWidget *window, int headerHeight, const QByteArray &eventType, void *message, qintptr *result) {
    if(eventType == "windows_generic_MSG"){
        MSG *msg = static_cast<MSG *>(message);

        if (msg->message == WM_NCCALCSIZE) {
            if (msg->wParam == TRUE) {
                *result = 0;
                return true;
            }
        }
        if(msg->message == WM_NCHITTEST){
            int x = GET_X_LPARAM(msg->lParam);
            int y = GET_Y_LPARAM(msg->lParam);
            QPoint localPos = window->mapFromGlobal(QPoint(x, y));
            const int borderWidth = 6;
            if (localPos.x() < borderWidth && localPos.y() < borderWidth) { *result = HTTOPLEFT; return true; }
            if (localPos.x() > window->width() - borderWidth && localPos.y() < borderWidth) { *result = HTTOPRIGHT; return true; }
            if (localPos.x() < borderWidth && localPos.y() > window->height() - borderWidth) { *result = HTBOTTOMLEFT; return true; }
            if (localPos.x() > window->width() - borderWidth && localPos.y() > window->height() - borderWidth) { *result = HTBOTTOMRIGHT; return true; }
            if (localPos.y() < borderWidth) { *result = HTTOP; return true; }
            if (localPos.y() > window->height() - borderWidth) { *result = HTBOTTOM; return true; }
            if (localPos.x() < borderWidth) { *result = HTLEFT; return true; }
            if (localPos.x() > window->width() - borderWidth) { *result = HTRIGHT; return true; }
            if (localPos.y() < headerHeight) {
                QWidget *child = window->childAt(localPos);
                if (!child || !qobject_cast<QPushButton*>(child)) {
                    *result = HTCAPTION;
                    return true;
                }
            }
        }
    }
    return false;
}