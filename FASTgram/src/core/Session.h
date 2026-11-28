#pragma once

class Session
{
private:
	static const int MAX_OPEN_ACCOUNTS = 10;
	int currentUserId;                       // -1 when no user is active
	int openAccountIds[MAX_OPEN_ACCOUNTS];   // All currently signed-in accounts (Feature A7)
	int openCount;

public:
	Session();

	void login(int userId);
	void logout();                           // Logs out active user & falls back to next open account
	void logoutAll();                        // Logs out all open accounts

	// Feature A7: Switch active account without re-typing password
	bool switchAccount(int userId);
	void removeAccount(int userId);          // Used when an account is deleted (Feature A6)

	bool isLoggedIn() const;
	int getCurrentUserId() const;
	int getOpenAccountCount() const;
	int getOpenAccountIdAt(int index) const; // Returns -1 if out of bounds
};