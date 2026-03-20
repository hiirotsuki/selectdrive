#include <windows.h>
#include <dbt.h>

#define IDC_COMBO_DRIVES  101
#define IDC_BTN_OK		102
#define IDC_BTN_CANCEL	103

static void FmtGB(char *buf, ULONGLONG bytes)
{
	/* express as tenths of a GB so we can print "X.Y GB" with integers */
	ULONGLONG tenths = bytes / (1024ULL * 1024ULL * 1024ULL / 10);
	wsprintfA(buf, "%lu.%lu GB", (ULONG)(tenths / 10), (ULONG)(tenths % 10));
}

static void PopulateDrives(HWND hCombo)
{
	DWORD mask = GetLogicalDrives();
	int lastIndex = -1;
	int lastRemovableIndex = -1;
	int comboIndex = 0;
	int i;

	for(i = 0; i < 26; i++)
	{
		char root[5];
		char label[MAX_PATH];
		UINT driveType;
		const char *typeTag;
		char sizeStr[32];
		char entry[MAX_PATH + 64];
		ULARGE_INTEGER totalBytes;

		if(!(mask & (1 << i)))
			continue;

		wsprintfA(root, "%c:\\", 'A' + i);

		label[0] = '\0';
		GetVolumeInformationA(root, label, sizeof(label),
							  NULL, NULL, NULL, NULL, 0);

		driveType = GetDriveTypeA(root);
		switch (driveType)
		{
			case DRIVE_REMOVABLE: typeTag = "Removable"; break;
			case DRIVE_FIXED:     typeTag = "Fixed";     break;
			case DRIVE_REMOTE:	typeTag = "Network";     break;
			case DRIVE_CDROM:    typeTag = "CD/DVD";     break;
			case DRIVE_RAMDISK:   typeTag = "RAM disk";  break;
			default:              typeTag = "Unknown";   break;
		}

		sizeStr[0] = '\0';
		if(GetDiskFreeSpaceExA(root, NULL, &totalBytes, NULL))
		{
			char gbBuf[32];
			FmtGB(gbBuf, totalBytes.QuadPart);
			wsprintfA(sizeStr, " %s", gbBuf);
		}

		if(label[0] != '\0')
			wsprintfA(entry, "%c: [%s] (%s)%s", 'A' + i, label, typeTag, sizeStr);
		else
			wsprintfA(entry, "%c: (%s)%s", 'A' + i, typeTag, sizeStr);

		SendMessageA(hCombo, CB_ADDSTRING, 0, (LPARAM)entry);
		lastIndex = comboIndex;
		if(driveType == DRIVE_REMOVABLE)
			lastRemovableIndex = comboIndex;
		comboIndex++;
	}

	{
		int selectIndex = (lastRemovableIndex >= 0) ? lastRemovableIndex : lastIndex;
		if (selectIndex >= 0)
			SendMessage(hCombo, CB_SETCURSEL, (WPARAM)selectIndex, 0);
	}
}

static void RefreshDrives(HWND hWnd)
{
	HWND hOK	= GetDlgItem(hWnd, IDC_BTN_OK);
	HWND hCombo = GetDlgItem(hWnd, IDC_COMBO_DRIVES);

	EnableWindow(hOK, FALSE);
	SendMessage(hCombo, CB_RESETCONTENT, 0, 0);
	PopulateDrives(hCombo);
	EnableWindow(hOK, TRUE);
}

static void LaunchScript(HWND hWnd, const char *driveLetter)
{
	char params[64];
	SHELLEXECUTEINFOA sei;

	wsprintfA(params, "/c script.bat %s", driveLetter);

	ZeroMemory(&sei, sizeof(sei));
	sei.cbSize	   = sizeof(sei);
	sei.fMask		= SEE_MASK_NOCLOSEPROCESS;
	sei.hwnd		 = hWnd;
	sei.lpVerb	   = "open";
	sei.lpFile	   = "cmd.exe";
	sei.lpParameters = params;
	sei.nShow		= SW_SHOW;

	if(!ShellExecuteExA(&sei))
	{
		char msg[128];
		wsprintfA(msg, "Failed to launch script.bat (error %lu)", GetLastError());
		MessageBoxA(hWnd, msg, "Error", MB_ICONERROR | MB_OK);
	}
}

static void OnOK(HWND hWnd)
{
	HWND hCombo = GetDlgItem(hWnd, IDC_COMBO_DRIVES);
	int sel = (int)SendMessage(hCombo, CB_GETCURSEL, 0, 0);
	char entry[MAX_PATH + 64];
	char driveLetter[4];
	char msg[64];
	int result;

	if(sel == CB_ERR)
	{
		MessageBoxA(hWnd, "No drive selected.", "Select Drive", MB_ICONWARNING | MB_OK);
		return;
	}

	entry[0] = '\0';
	SendMessageA(hCombo, CB_GETLBTEXT, (WPARAM)sel, (LPARAM)entry);

	/* entry is "X: [Label] ..." - grab just the first two chars */
	driveLetter[0] = entry[0];
	driveLetter[1] = entry[1];
	driveLetter[2] = '\0';

	wsprintfA(msg, "Run script.bat with drive %s?", driveLetter);
	result = MessageBoxA(hWnd, msg, "Confirm", MB_ICONQUESTION | MB_YESNO);
	if(result == IDYES)
	{
		LaunchScript(hWnd, driveLetter);
		PostQuitMessage(0);
	}
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
		case WM_CREATE:
		{
			HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

			HWND hCombo = CreateWindowExA(
				0, "COMBOBOX", NULL,
				WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST | WS_VSCROLL,
				20, 20, 260, 200,
				hWnd, (HMENU)(INT_PTR)IDC_COMBO_DRIVES,
				((LPCREATESTRUCT)lParam)->hInstance, NULL);
			SendMessage(hCombo, WM_SETFONT, (WPARAM)hFont, TRUE);
			PopulateDrives(hCombo);

			HWND hOK = CreateWindowExA(
				0, "BUTTON", "OK",
				WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
				20, 60, 90, 28,
				hWnd, (HMENU)(INT_PTR)IDC_BTN_OK,
				((LPCREATESTRUCT)lParam)->hInstance, NULL);
			SendMessage(hOK, WM_SETFONT, (WPARAM)hFont, TRUE);

			HWND hCancel = CreateWindowExA(
				0, "BUTTON", "Cancel",
				WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
				130, 60, 90, 28,
				hWnd, (HMENU)(INT_PTR)IDC_BTN_CANCEL,
				((LPCREATESTRUCT)lParam)->hInstance, NULL);
			SendMessage(hCancel, WM_SETFONT, (WPARAM)hFont, TRUE);

			break;
		}
		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
			case IDC_BTN_OK:
				OnOK(hWnd);
				break;
			case IDC_BTN_CANCEL:
				PostQuitMessage(0);
				break;
			}
			break;
		case WM_DEVICECHANGE:
			if (wParam == DBT_DEVICEARRIVAL || wParam == DBT_DEVICEREMOVECOMPLETE)
				RefreshDrives(hWnd);
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		default:
			return DefWindowProcA(hWnd, msg, wParam, lParam);
		}
	return 0;
}

int WINAPI WinMainCRTStartup(void)
{
	HINSTANCE hInstance = GetModuleHandleA(NULL);

	WNDCLASSEXA wc;
	ZeroMemory(&wc, sizeof(wc));
	wc.cbSize        = sizeof(wc);
	wc.lpfnWndProc   = WndProc;
	wc.hInstance     = hInstance;
	wc.hCursor       = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
	wc.lpszClassName = "SelectDriveWnd";
	wc.hIcon         = LoadIcon(NULL, IDI_APPLICATION);
	RegisterClassExA(&wc);

	HWND hWnd = CreateWindowExA(
		0, "SelectDriveWnd", "Select Drive",
		WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
		CW_USEDEFAULT, CW_USEDEFAULT, 320, 135,
		NULL, NULL, hInstance, NULL);

	ShowWindow(hWnd, SW_SHOWDEFAULT);
	UpdateWindow(hWnd);

	MSG message;
	while (GetMessage(&message, NULL, 0, 0))
	{
		TranslateMessage(&message);
		DispatchMessage(&message);
	}
	ExitProcess((UINT)message.wParam);
}
