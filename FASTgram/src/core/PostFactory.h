#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "../models/Post.h"

struct PostData
{
	int authorId = 0;
	std::string caption;
	std::string imagePath;
	std::vector<std::string> images;
	std::string question;
	std::vector<std::string> options;
	std::string title;       // For NoticePost
	std::string itemName;    // For LostFoundPost
	std::string location;    // For LostFoundPost
};

class PostFactory
{
public:
	PostFactory() = delete;

	static Post* createBlank(uint8_t tag);
	static Post* create(PostType type, const PostData& data);
};
