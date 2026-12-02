# A hidden widget that takes the Meta key for the bar (see main.qml).
plasma_add_applet(org.kde.liquidshell.launcher
    QML_SOURCES
        main.qml
    GENERATE_APPLET_CLASS
)
target_include_directories(org.kde.liquidshell.launcher PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
