#pragma once
#include <unordered_map>

class Language
{
private:
	static Language *singleton;
	std::unordered_map<wstring, wstring> translations;
	void loadDefaults();
public:
	Language();
    static Language *getInstance();
    wstring getElement(wstring elementId, ...);
	wstring getElement(const wstring& elementId, va_list args);
    wstring getElementName(const wstring& elementId);
    wstring getElementDescription(const wstring& elementId);
};