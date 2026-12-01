#include "Session.h"
#include <stdexcept>

Session::Session() : currentUserId(-1), openCount(0)
{
	for (int i = 0; i < MAX_OPEN_ACCOUNTS; ++i)
	{
		openAccountIds[i] = -1;
	}
}

void Session::login(int userId)
{
	if (userId < 0)
	{
		throw std::invalid_argument("User ID cannot be negative");
	}

	bool alreadyOpen = false;
	for (int i = 0; i < openCount; ++i)
	{
		if (openAccountIds[i] == userId)
		{
			alreadyOpen = true;
			break;
		}
	}

	if (!alreadyOpen)
	{
		if (openCount >= MAX_OPEN_ACCOUNTS)
		{
			throw std::runtime_error("Maximum open accounts limit reached");
		}
		openAccountIds[openCount++] = userId;
	}

	currentUserId = userId;
}

void Session::logout()
{
	if (currentUserId == -1)
	{
		return;
	}
	removeAccount(currentUserId);
}

void Session::logoutAll()
{
	for (int i = 0; i < MAX_OPEN_ACCOUNTS; ++i)
	{
		openAccountIds[i] = -1;
	}
	openCount = 0;
	currentUserId = -1;
}

bool Session::switchAccount(int userId)
{
	for (int i = 0; i < openCount; ++i)
	{
		if (openAccountIds[i] == userId)
		{
			currentUserId = userId;
			return true;
		}
	}
	return false;
}

void Session::removeAccount(int userId)
{
	for (int i = 0; i < openCount; ++i)
	{
		if (openAccountIds[i] == userId)
		{
			for (int j = i; j < openCount - 1; ++j)
			{
				openAccountIds[j] = openAccountIds[j + 1];
			}
			openAccountIds[openCount - 1] = -1;
			--openCount;
			break;
		}
	}

	if (currentUserId == userId)
	{
		currentUserId = (openCount == 0) ? -1 : openAccountIds[openCount - 1];
	}
}

bool Session::isLoggedIn() const
{
	return currentUserId != -1;
}

int Session::getCurrentUserId() const
{
	return currentUserId;
}

int Session::getOpenAccountCount() const
{
	return openCount;
}

int Session::getOpenAccountIdAt(int index) const
{
	if (index < 0 || index >= openCount)
	{
		return -1;
	}
	return openAccountIds[index];
}