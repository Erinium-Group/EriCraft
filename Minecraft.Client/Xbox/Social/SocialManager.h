#pragma once

// Windows stub for Xbox Social SocialManager.
class CSocialManager
{
public:
	static CSocialManager *Instance()
	{
		static CSocialManager s_instance;
		return &s_instance;
	}

	bool IsTitleAllowedToPostImages() { return false; }
	bool AreAllUsersAllowedToPostImages() { return false; }
};
