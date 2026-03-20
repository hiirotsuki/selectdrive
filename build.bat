cl /nologo /W4 /O2 /GS- ^
    /D_WIN32_WINNT=0x0501 /DWINVER=0x0501 ^
    selectdrive.c ^
    /link ^
    /SUBSYSTEM:WINDOWS,5.01 ^
    /NODEFAULTLIB ^
    /ENTRY:WinMainCRTStartup ^
    shell32.lib user32.lib gdi32.lib kernel32.lib
