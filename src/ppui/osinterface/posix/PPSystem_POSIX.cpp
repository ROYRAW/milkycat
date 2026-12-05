/*
 *  ppui/osinterface/posix/PPSystem_POSIX.cpp
 *
 *  Copyright 2009 Peter Barth
 *
 *  This file is part of Milkytracker.
 *
 *  Milkytracker is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Milkytracker is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Milkytracker.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
 *  PPSystem_POSIX.cpp
 *  MilkyTracker
 *
 *  Created by Peter Barth on Thu Mar 10 2005.
 *
 */

#include "PPSystem_POSIX.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <dirent.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/types.h>

#ifdef __PSP__
#include <pspkernel.h>
#include <sys/syslimits.h>
#endif

#ifdef __AMIGA__
#include <sys/syslimits.h>
#endif

#ifdef __HAIKU__
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Path.h>
#endif

SYSCHAR System::buffer[PATH_MAX+1];

namespace
{
SYSCHAR tempDirectory[PATH_MAX+1] = {0};

void cleanupTempDirectory()
{
	if (!tempDirectory[0])
		return;

	DIR* dir = opendir(tempDirectory);
	if (dir)
	{
		while (struct dirent* entry = readdir(dir))
		{
			if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
				continue;
			SYSCHAR path[PATH_MAX+1];
			snprintf(path, sizeof(path), "%s/%s", tempDirectory, entry->d_name);
			unlink(path);
		}
		closedir(dir);
	}
	rmdir(tempDirectory);
	tempDirectory[0] = 0;
}

bool createPrivateTempDirectory(const char* base)
{
	if (!base || !*base)
		return false;

	const size_t length = strlen(base);
	const bool separator = length > 0 && base[length - 1] == '/';
	snprintf(tempDirectory, sizeof(tempDirectory), "%s%smilkycat-XXXXXX", base,
			 separator ? "" : "/");
	char* created = mkdtemp(tempDirectory);
	if (!created)
	{
		tempDirectory[0] = 0;
		return false;
	}
	atexit(cleanupTempDirectory);
	return true;
}
}

const SYSCHAR* System::getTempFileName()
{
	if (!tempDirectory[0])
	{
		const char* tempBase = getenv("TMPDIR");
		if (!createPrivateTempDirectory(tempBase))
		{
			if (!createPrivateTempDirectory("/tmp"))
			{
				const char* home = getenv("HOME");
				if (!createPrivateTempDirectory(home))
				{
					buffer[0] = 0;
					return buffer;
				}
			}
		}
	}

	snprintf(buffer, sizeof(buffer), "%s/milkycatXXXXXX", tempDirectory);
	const int fd = mkstemp(buffer);
	if (fd < 0)
	{
		buffer[0] = 0;
		return buffer;
	}
	close(fd);
	return buffer;
}

const SYSCHAR* System::getConfigFileName()
{
#ifdef __HAIKU__
	BPath path;
	find_directory(B_USER_SETTINGS_DIRECTORY, &path);
	path.Append("MilkyTracker");
	
	BEntry dirEntry(path.Path());
	if (!dirEntry.Exists()) {
		// MilkyTracker settings dir doesn't exist, create it
		BDirectory temp;
		temp.CreateDirectory(path.Path(), NULL);
	}
	
	path.Append("milkytracker_config");
	strcpy(buffer, path.Path());	
	return buffer;
#else
	char *home = getenv("HOME");
	if(!home)
	{
		// If $HOME isn't set, save in the current dir
		strncpy(buffer, "milkycat_config", PATH_MAX);
		return buffer;
	}
	// Location based on xdg basedir spec (isolated from MilkyTracker)
	char *xdg_config_home = getenv("XDG_CONFIG_HOME");
	if(xdg_config_home)
		strncpy(buffer, xdg_config_home, PATH_MAX);
	else
	{
		strncpy(buffer, home, PATH_MAX);
		strncat(buffer, "/.config", PATH_MAX);
	}
	mkdir(buffer, S_IRWXU);
	strncat(buffer, "/milkycat", PATH_MAX);
	mkdir(buffer, S_IRWXU);
	strncat(buffer, "/config", PATH_MAX);
	return buffer;
#endif
}

void System::msleep(int msecs)
{
	if (msecs < 0)
		return;
#ifdef __PSP__
	sceKernelDelayThreadCB(msecs*1000);
#elif defined(__AROS__)
	// usleep is not implemented on AROS
	sleep(msecs < 1000 ? 1 : msecs/1000);
#else
	usleep(msecs*1000);
#endif
}
