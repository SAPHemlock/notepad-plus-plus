// This file is part of Notepad++ project
// Copyright (C)2021 Don HO <don.h@free.fr>

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// at your option any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.



#include "lastRecentFileList.h"
#include "menuCmdID.h"
#include "localization.h"

using namespace std;

void LastRecentFileList::initMenu(HMENU hMenu, int idBase, int posBase, Accelerator *pAccelerator, bool doSubMenu)
{
	if (doSubMenu)
	{
		_hParentMenu = hMenu;
		_hMenu = ::CreatePopupMenu();
	}
	else
	{
		_hParentMenu = NULL;
		_hMenu = hMenu;
	}

	_idBase = idBase;
	_posBase = posBase;
	_pAccelerator = pAccelerator;
	_nativeLangEncoding = NPP_CP_WIN_1252;

	for (size_t i = 0 ; i < sizeof(_idFreeArray) ; ++i)
		_idFreeArray[i] = true;
}


void LastRecentFileList::switchMode()
{
	//Remove all menu items
	::RemoveMenu(_hMenu, IDM_FILE_RESTORELASTCLOSEDFILE, MF_BYCOMMAND);
	::RemoveMenu(_hMenu, IDM_OPEN_ALL_RECENT_FILE, MF_BYCOMMAND);
	::RemoveMenu(_hMenu, IDM_CLEAN_RECENT_FILE_LIST, MF_BYCOMMAND);

	for (int i = 0; i < _size; ++i)
	{
		::RemoveMenu(_hMenu, _lrfl.at(i)._id, MF_BYCOMMAND);
	}

	if (_hParentMenu == NULL) // mode main menu
	{	if (_size > 0)
		{
			::RemoveMenu(_hMenu, _posBase, MF_BYPOSITION);
			::RemoveMenu(_hMenu, _posBase, MF_BYPOSITION);
		}
		// switch to sub-menu mode
		_hParentMenu = _hMenu;
		_hMenu = ::CreatePopupMenu();
		::RemoveMenu(_hMenu, _posBase+1, MF_BYPOSITION);
	}
	else // mode sub-menu
	{
		if (_size > 0)
		{
			::RemoveMenu(_hParentMenu, _posBase, MF_BYPOSITION);
			::RemoveMenu(_hParentMenu, _posBase, MF_BYPOSITION);
		}
		// switch to main menu mode
		::DestroyMenu(_hMenu);
		_hMenu = _hParentMenu;
		_hParentMenu = NULL;
	}
	_hasSeparators = false;
}

void LastRecentFileList::updateMenu()
{
	NppParameters& nppParam = NppParameters::getInstance();

	if (!_hasSeparators && _size > 0) 
	{	
		//add separators
		NativeLangSpeaker *pNativeLangSpeaker = nppParam.getNativeLangSpeaker();

		wstring recentFileList = pNativeLangSpeaker->getSubMenuEntryName("file-recentFiles");
		wstring openRecentClosedFile = pNativeLangSpeaker->getNativeLangMenuString(IDM_FILE_RESTORELASTCLOSEDFILE);
		wstring openAllFiles = pNativeLangSpeaker->getNativeLangMenuString(IDM_OPEN_ALL_RECENT_FILE);
		wstring cleanFileList = pNativeLangSpeaker->getNativeLangMenuString(IDM_CLEAN_RECENT_FILE_LIST);

		if (recentFileList == L"")
			recentFileList = L"&Recent Files";
		if (openRecentClosedFile == L"")
			openRecentClosedFile = L"Restore Recent Closed File";
		if (openAllFiles == L"")
			openAllFiles = L"Open All Recent Files";
		if (cleanFileList == L"")
			cleanFileList = L"Empty Recent Files List";

		if (!isSubMenuMode())
			::InsertMenu(_hMenu, _posBase + 0, MF_BYPOSITION, static_cast<UINT_PTR>(-1), 0);

		::InsertMenu(_hMenu, _posBase + 1, MF_BYPOSITION, IDM_FILE_RESTORELASTCLOSEDFILE, openRecentClosedFile.c_str());
		::InsertMenu(_hMenu, _posBase + 2, MF_BYPOSITION, IDM_OPEN_ALL_RECENT_FILE, openAllFiles.c_str());
		::InsertMenu(_hMenu, _posBase + 3, MF_BYPOSITION, IDM_CLEAN_RECENT_FILE_LIST, cleanFileList.c_str());
		::InsertMenu(_hMenu, _posBase + 4, MF_BYPOSITION, static_cast<UINT_PTR>(-1), 0);
		_hasSeparators = true;

		if (isSubMenuMode())
		{
			::InsertMenu(_hParentMenu, _posBase + 0, MF_BYPOSITION | MF_POPUP, reinterpret_cast<UINT_PTR>(_hMenu), (LPCTSTR)recentFileList.c_str());
			::InsertMenu(_hParentMenu, _posBase + 1, MF_BYPOSITION, static_cast<UINT_PTR>(-1), 0);
		}
	}
	else if (_hasSeparators && _size == 0) 	//remove separators
	{
		::RemoveMenu(_hMenu, _posBase + 4, MF_BYPOSITION);
		::RemoveMenu(_hMenu, IDM_CLEAN_RECENT_FILE_LIST, MF_BYCOMMAND);
		::RemoveMenu(_hMenu, IDM_OPEN_ALL_RECENT_FILE, MF_BYCOMMAND);
		::RemoveMenu(_hMenu, IDM_FILE_RESTORELASTCLOSEDFILE, MF_BYCOMMAND);
		::RemoveMenu(_hMenu, _posBase + 0, MF_BYPOSITION);
		_hasSeparators = false;

		if (isSubMenuMode())
		{
			// Remove "Recent Files" Entry and the separator from the main menu
			::RemoveMenu(_hParentMenu, _posBase + 1, MF_BYPOSITION);
			::RemoveMenu(_hParentMenu, _posBase + 0, MF_BYPOSITION);

			// Remove the last left separator from the submenu
			::RemoveMenu(_hMenu, 0, MF_BYPOSITION);
		}
	}

	_pAccelerator->updateFullMenu();

	//Remove all menu items
	for (int i = 0; i < _size; ++i) 
	{
		::RemoveMenu(_hMenu, _lrfl.at(i)._id, MF_BYCOMMAND);
	}
	//Then readd them, so everything stays in sync.
	// Pinned items are shown first (with a pin marker), then the rest
	int displayPos = 0;
	for (int pass = 0; pass < 2; ++pass)
	{
		for (int j = 0; j < _size; ++j)
		{
			const bool showThisItem = (pass == 0) ? _lrfl.at(j)._pinned : !_lrfl.at(j)._pinned;
			if (!showThisItem)
				continue;

			wstring strBuffer(BuildMenuFileName(nppParam.getRecentFileCustomLength(), displayPos, _lrfl.at(j)._name));
			if (_lrfl.at(j)._pinned)
				strBuffer = L"\U0001F4CC " + strBuffer;	// pin marker
			::InsertMenu(_hMenu, _posBase + displayPos, MF_BYPOSITION, _lrfl.at(j)._id, strBuffer.c_str());
			++displayPos;
		}
	}
	
}

void LastRecentFileList::add(const wchar_t *fn) 
{
	if (_userMax == 0 || _locked)
		return;

	int index = find(fn);
	if (index != -1)
	{
		//already in list
		if (_lrfl.at(index)._pinned)
			return;	//pinned items are not bumped

		//bump upwards (keep the same ID)
		RecentItem item = _lrfl.at(index);
		_lrfl.erase(_lrfl.begin() + index);
		_lrfl.push_front(item);
		updateMenu();
		return;
	}

	//not in list: add at the front
	RecentItem itemToAdd(fn);
	if (_size == _userMax)
	{
		//remove the oldest non-pinned item
		int toRemove = findLastNonPinned();
		if (toRemove == -1)
			return;	//all items are pinned, nothing to remove
		itemToAdd._id = _lrfl.at(toRemove)._id;
		_lrfl.erase(_lrfl.begin() + toRemove);
	}
	else
	{
		itemToAdd._id = popFirstAvailableID();
		++_size;
	}
	_lrfl.push_front(itemToAdd);
	updateMenu();
}

void LastRecentFileList::remove(const wchar_t *fn) 
{ 
	int index = find(fn);
	if (index != -1)
		remove(index);
}

void LastRecentFileList::remove(size_t index) 
{
	if (_size == 0 || _locked)
		return;
	if (index < _lrfl.size())
	{
		::RemoveMenu(_hMenu, _lrfl.at(index)._id, MF_BYCOMMAND);
		setAvailable(_lrfl.at(index)._id);
		_lrfl.erase(_lrfl.begin() + index);
		--_size;
		updateMenu();
	}
}


void LastRecentFileList::clear() 
{
	if (_size == 0)
		return;

	for (int i = (_size-1); i >= 0; i--) 
	{
		if (_lrfl.at(i)._pinned)
			continue;	//pinned items are not removed
		::RemoveMenu(_hMenu, _lrfl.at(i)._id, MF_BYCOMMAND);
		setAvailable(_lrfl.at(i)._id);
		_lrfl.erase(_lrfl.begin() + i);
	}
	_size = (int)_lrfl.size();
	updateMenu();
}


wstring & LastRecentFileList::getItem(int id) 
{
	int i = 0;
	for (; i < _size; ++i)
	{
		if (_lrfl.at(i)._id == id)
			break;
	}

	if (i == _size)
		i = 0;

	return _lrfl.at(i)._name;	//if not found, return first
}

wstring & LastRecentFileList::getIndex(int index)
{
	return _lrfl.at(index)._name;	//if not found, return first
}


void LastRecentFileList::setUserMaxNbLRF(int size)
{
	_userMax = size;
	if (_size > _userMax) 
	{	//start popping items (pinned items are not removed)
		int toPop = _size-_userMax;
		while (toPop > 0) 
		{
			int toRemove = findLastNonPinned();
			if (toRemove == -1)
				break;	//all remaining items are pinned
			::RemoveMenu(_hMenu, _lrfl.at(toRemove)._id, MF_BYCOMMAND);
			setAvailable(_lrfl.at(toRemove)._id);
			_lrfl.erase(_lrfl.begin() + toRemove);
			--_size;
			toPop--;
		}

		updateMenu();
	}
}



void LastRecentFileList::saveLRFL()
{
	NppParameters& nppParams = NppParameters::getInstance();
	if (nppParams.writeRecentFileHistorySettings(_userMax))
	{
		for (int i = _size - 1; i >= 0; i--)	//reverse order: so loading goes in correct order
		{
			nppParams.writeHistory(_lrfl.at(i)._name.c_str());
		}
		nppParams.savePinnedRecentFiles(getPinnedFiles());
	}
}

std::vector<std::wstring> LastRecentFileList::getPinnedFiles() const
{
	std::vector<std::wstring> pinnedFiles;
	for (int i = 0; i < _size; ++i)
	{
		if (_lrfl.at(i)._pinned)
			pinnedFiles.push_back(_lrfl.at(i)._name);
	}
	return pinnedFiles;
}

void LastRecentFileList::togglePin(size_t index)
{
	if (index >= _lrfl.size())
		return;
	_lrfl.at(index)._pinned = !_lrfl.at(index)._pinned;
	updateMenu();
}

void LastRecentFileList::setPinned(const wchar_t *fn, bool pinned)
{
	int index = find(fn);
	if (index != -1)
	{
		_lrfl.at(index)._pinned = pinned;
		updateMenu();
	}
}

bool LastRecentFileList::isPinned(const wchar_t *fn) const
{
	int index = find(fn);
	return (index != -1) && _lrfl.at(index)._pinned;
}

int LastRecentFileList::findIndexById(int id) const
{
	for (int i = 0; i < _size; ++i)
	{
		if (_lrfl.at(i)._id == id)
			return i;
	}
	return -1;
}

int LastRecentFileList::findLastNonPinned() const
{
	for (int i = (_size-1); i >= 0; --i)
	{
		if (!_lrfl.at(i)._pinned)
			return i;
	}
	return -1;
}


int LastRecentFileList::find(const wchar_t *fn) const
{
	for (int i = 0; i < _size; ++i)
	{
		if (wcscmp(_lrfl.at(i)._name.c_str(), fn) == 0)
		{
			return i;
		}
	}
	return -1;
}

int LastRecentFileList::popFirstAvailableID() 
{
	for (int i = 0 ; i < NB_MAX_LRF_FILE ; ++i)
	{
		if (_idFreeArray[i])
		{
			_idFreeArray[i] = false;
			return i + _idBase;
		}
	}
	return 0;
}

void LastRecentFileList::setAvailable(int id)
{
	int index = id - _idBase;
	_idFreeArray[index] = true;
}
