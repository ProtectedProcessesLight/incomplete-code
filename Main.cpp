#include <windows.h>
#include <string>
#include <tchar.h>
#include <vector>
#include <map>

int publicCount = 0;
int publicStartIndex = 0;
int publicEndIndex;
int publicIndex = 0;
DWORD readSize = 0;
std::map<std::wstring, std::wstring> KVPair;
std::vector<TCHAR> valueArr;
std::vector<TCHAR> keyArr;
std::wstring keyWStr;
std::wstring valueWStr;
std::vector<TCHAR> gameConfig;
TCHAR currentPath[MAX_PATH + 1] = { };
TCHAR gamePath[MAX_PATH + 1] = { };
int pathMaxBufferSize = MAX_PATH + 1;
TCHAR readBuffer[64] = { };
UINT quotationMarks = 0;
BOOL INVHANDLEFLAG = FALSE;

void cleanup(HANDLE hConfigFile)
{
	if (INVHANDLEFLAG == TRUE)
	{
		ExitProcess(1);
	}
	if (hConfigFile != INVALID_HANDLE_VALUE)
	{
		CloseHandle(hConfigFile);
	}
}

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd)
{
	GetCurrentDirectory
	(
		MAX_PATH,
		currentPath
	);
	TCHAR configFilePath[MAX_PATH + 1] = {};
	wcscpy_s(configFilePath, pathMaxBufferSize, currentPath);
	wcscat_s(configFilePath, pathMaxBufferSize, L"\\SmartBackupConfig.ini");
	HANDLE hConfigFile = CreateFile
	(
		configFilePath,
		GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ,
		NULL,
		OPEN_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		NULL
	);
	if (hConfigFile == INVALID_HANDLE_VALUE)
	{
		// 输出或处理错误
		INVHANDLEFLAG = TRUE;
	}

	// 正确地按字符数量读取（ReadFile 返回字节数）
	while (true)
	{
		ZeroMemory(readBuffer, sizeof(readBuffer));
		readSize = 0;
		if (!ReadFile(hConfigFile, readBuffer, sizeof(readBuffer), &readSize, NULL))
		{
			break;
		}
		if (readSize == 0)
		{
			break;
		}

		// readSize 是字节数，转换为字符数
		size_t charsRead = readSize / sizeof(TCHAR);
		for (size_t i = 0; i < charsRead; ++i)
		{
			TCHAR ch = readBuffer[i];
			if (ch == L'\0')
			{
				break;
			}
			gameConfig.push_back(ch);
		}
	}

	// 更稳健的解析状态机，避免把 ':' 等分隔符当作值
	enum class ParseState { Outside, InKey, AfterKey, InValue };
	ParseState state = ParseState::Outside;
	keyArr.clear();
	valueArr.clear();

	for (size_t i = 0; i < gameConfig.size(); ++i)
	{
		TCHAR ch = gameConfig[i];

		if (ch == L'"')
		{
			if (state == ParseState::Outside)
			{
				// 开始收集 key
				keyArr.clear();
				state = ParseState::InKey;
				continue;
			}
			else if (state == ParseState::InKey)
			{
				// 结束 key，等待值的起始引号
				keyWStr.assign(keyArr.begin(), keyArr.end());
				keyArr.clear();
				state = ParseState::AfterKey; // 等待 ':' 和随后的值的起始引号
				continue;
			}
			else if (state == ParseState::AfterKey)
			{
				// 遇到值的起始引号，开始收集 value
				valueArr.clear();
				state = ParseState::InValue;
				continue;
			}
			else if (state == ParseState::InValue)
			{
				// 结束 value，存储并重置到 Outside
				valueWStr.assign(valueArr.begin(), valueArr.end());
				valueArr.clear();
				state = ParseState::Outside;
				KVPair.emplace(keyWStr, valueWStr);
				continue;
			}
		}

		// 非引号字符按当前状态处理
		if (state == ParseState::InKey)
		{
			keyArr.push_back(ch);
		}
		else if (state == ParseState::InValue)
		{
			valueArr.push_back(ch);
		}
		else
		{
			// state == Outside 或 AfterKey：跳过分隔符与空白
			// 可根据需要扩展对转义等情况的处理
		}
	}

	// 修复：将 std::map<std::wstring, std::wstring> KVPair 的访问方式改为 std::wstring
	// gamePath 是 TCHAR 数组，KVPair["GamePath"] 返回 std::wstring，需转换为 TCHAR*
	// 这里假设项目使用 UNICODE，TCHAR 实际为 wchar_t

	auto it = KVPair.find(L"GamePath");
	if (it != KVPair.end())
	{
		// std::wstring 转 TCHAR[]
		wcsncpy_s(gamePath, pathMaxBufferSize, it->second.c_str(), pathMaxBufferSize - 1);
	}
	cleanup(hConfigFile);
	return 0;
}