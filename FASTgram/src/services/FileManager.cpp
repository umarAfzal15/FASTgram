#include "FileManager.h"
#include "core/Exceptions.h"
#include "models/Student.h"
#include "models/Faculty.h"
#include "models/Society.h"
#include "models/Admin.h"
#include "models/TextMessage.h"
#include "models/PhotoMessage.h"
#include "models/SharedPostMessage.h"
#include "models/LikeNotification.h"
#include "models/CommentNotification.h"
#include "models/FollowNotification.h"
#include <filesystem>
#include <fstream>
#include <functional>
#include <sstream>

namespace fs = std::filesystem;

namespace
{
	constexpr char MAGIC_HEADER[4] = { 'F', 'T', 'G', '1' };
	constexpr uint16_t FILE_VERSION = 1;
	constexpr uint32_t MAX_RECORD_SIZE = 1000000;

	void writeString(std::ostream& out, const std::string& str)
	{
		uint32_t len = static_cast<uint32_t>(str.size());
		out.write(reinterpret_cast<const char*>(&len), sizeof(len));
		if (len > 0)
		{
			out.write(str.data(), static_cast<std::streamsize>(len));
		}
	}

	std::string readString(std::istream& in)
	{
		uint32_t len = 0;
		in.read(reinterpret_cast<char*>(&len), sizeof(len));
		if (!in || len > MAX_RECORD_SIZE)
		{
			throw FileCorruptException("Damaged file: invalid string length");
		}
		std::string str(len, '\0');
		if (len > 0)
		{
			in.read(&str[0], static_cast<std::streamsize>(len));
			if (!in)
			{
				throw FileCorruptException("Damaged file: unexpected EOF reading string");
			}
		}
		return str;
	}

	void writeHeader(std::ostream& out)
	{
		out.write(MAGIC_HEADER, sizeof(MAGIC_HEADER));
		uint16_t version = FILE_VERSION;
		out.write(reinterpret_cast<const char*>(&version), sizeof(version));
	}

	void verifyHeader(std::istream& in)
	{
		char magic[4] = {};
		in.read(magic, sizeof(magic));
		if (!in || std::string(magic, 4) != std::string(MAGIC_HEADER, 4))
		{
			throw FileCorruptException("Wrong or damaged file: invalid FTG1 header");
		}

		uint16_t version = 0;
		in.read(reinterpret_cast<char*>(&version), sizeof(version));
		if (!in || version != FILE_VERSION)
		{
			throw FileCorruptException("Wrong or damaged file: unsupported version");
		}
	}

	void writeRecord(std::ostream& out, uint8_t tag, const Serializable& obj)
	{
		std::ostringstream recordStream(std::ios::binary);
		obj.write(recordStream);
		std::string payload = recordStream.str();

		uint32_t size = static_cast<uint32_t>(payload.size());
		out.write(reinterpret_cast<const char*>(&tag), sizeof(tag));
		out.write(reinterpret_cast<const char*>(&size), sizeof(size));
		if (size > 0)
		{
			out.write(payload.data(), static_cast<std::streamsize>(payload.size()));
		}
	}

	void readRecord(std::istream& in, uint8_t& outTag, std::string& outPayload)
	{
		outTag = 0;
		in.read(reinterpret_cast<char*>(&outTag), sizeof(outTag));
		if (!in)
		{
			throw FileCorruptException("Damaged file: unexpected EOF reading record tag");
		}

		uint32_t size = 0;
		in.read(reinterpret_cast<char*>(&size), sizeof(size));
		if (!in)
		{
			throw FileCorruptException("Damaged file: unexpected EOF reading record size");
		}

		if (size > MAX_RECORD_SIZE)
		{
			throw FileCorruptException("Damaged file: record size exceeds limit");
		}

		outPayload.assign(size, '\0');
		if (size > 0)
		{
			in.read(&outPayload[0], static_cast<std::streamsize>(size));
			if (!in)
			{
				throw FileCorruptException("Damaged file: unexpected EOF reading record bytes");
			}
		}
	}

	void writeAtomicBinaryFile(const std::string& dataFolder, const std::string& filename, const std::function<void(std::ostream&)>& writer)
	{
		fs::create_directories(dataFolder);

		const fs::path folderPath(dataFolder);
		const fs::path datFinal = folderPath / filename;
		const fs::path datTmp = folderPath / (filename + ".tmp");

		{
			std::ofstream out(datTmp, std::ios::binary | std::ios::trunc);
			if (!out)
			{
				throw FileCorruptException("Failed to open temporary file for " + filename);
			}

			writeHeader(out);
			writer(out);

			out.flush();
			if (!out)
			{
				throw FileCorruptException("Error occurred while writing " + filename + ".tmp");
			}
		}

		if (fs::exists(datFinal))
		{
			fs::remove(datFinal);
		}
		fs::rename(datTmp, datFinal);
	}
}

FileManager::FileManager(const std::string& dataFolder) : dataFolder(dataFolder)
{
}

Account* FileManager::createAccount(uint8_t tag) const
{
	switch (tag)
	{
	case 0:
		return new Student();
	case 1:
		return new Faculty();
	case 2:
		return new Society();
	case 3:
		return new Admin();
	default:
		throw FileCorruptException("Damaged file: unknown account type tag");
	}
}

Message* FileManager::createMessage(uint8_t tag) const
{
	switch (tag)
	{
	case 0:
		return new TextMessage();
	case 1:
		return new PhotoMessage();
	case 2:
		return new SharedPostMessage();
	default:
		throw FileCorruptException("Damaged file: unknown message type tag");
	}
}

Notification* FileManager::createNotification(uint8_t tag) const
{
	switch (tag)
	{
	case 0:
		return new LikeNotification();
	case 1:
		return new CommentNotification();
	case 2:
		return new FollowNotification();
	default:
		throw FileCorruptException("Damaged file: unknown notification type tag");
	}
}

void FileManager::saveUsers(const UserManager& users) const
{
	writeAtomicBinaryFile(dataFolder, "users.dat", [&users](std::ostream& out) {
		const std::vector<Account*>& allAccounts = users.getAllAccounts();
		uint32_t count = static_cast<uint32_t>(allAccounts.size());
		out.write(reinterpret_cast<const char*>(&count), sizeof(count));

		for (const Account* acc : allAccounts)
		{
			uint8_t tag = static_cast<uint8_t>(acc->getType());
			writeRecord(out, tag, *acc);
		}
		});

	const fs::path folderPath(dataFolder);
	const fs::path idxFinal = folderPath / "users_index.txt";
	const fs::path idxTmp = folderPath / "users_index.txt.tmp";

	{
		std::ofstream idxOut(idxTmp, std::ios::trunc);
		if (!idxOut)
		{
			throw FileCorruptException("Failed to open temporary file for users_index.txt");
		}

		for (const Account* acc : users.getAllAccounts())
		{
			const Student* stu = dynamic_cast<const Student*>(acc);
			std::string rollStr = (stu != nullptr) ? stu->getRollNumber().toString() : "-";

			idxOut << acc->getUsername() << "," << rollStr << "," << acc->getId() << "\n";
		}

		idxOut.flush();
		if (!idxOut)
		{
			throw FileCorruptException("Error occurred while writing users_index.txt.tmp");
		}
	}

	if (fs::exists(idxFinal))
	{
		fs::remove(idxFinal);
	}
	fs::rename(idxTmp, idxFinal);
}

void FileManager::loadUsers(UserManager& users) const
{
	const fs::path datPath = fs::path(dataFolder) / "users.dat";
	if (!fs::exists(datPath))
	{
		return;
	}

	std::ifstream in(datPath, std::ios::binary);
	if (!in)
	{
		throw FileCorruptException("Failed to open users.dat for reading");
	}

	verifyHeader(in);

	uint32_t count = 0;
	in.read(reinterpret_cast<char*>(&count), sizeof(count));
	if (!in)
	{
		throw FileCorruptException("Damaged file: could not read account count");
	}

	for (uint32_t i = 0; i < count; ++i)
	{
		uint8_t tag = 0;
		std::string payload;
		readRecord(in, tag, payload);

		Account* account = createAccount(tag);
		try
		{
			std::istringstream recordStream(payload, std::ios::binary);
			account->read(recordStream);
			users.addAccount(account);
		}
		catch (...)
		{
			delete account;
			throw;
		}
	}
}

void FileManager::saveComments(const std::vector<Comment*>& comments) const
{
	writeAtomicBinaryFile(dataFolder, "comments.dat", [&comments](std::ostream& out) {
		uint32_t count = 0;
		for (int i = 0; i < static_cast<int>(comments.size()); i++)
		{
			if (comments[i] != nullptr)
			{
				count++;
			}
		}
		out.write(reinterpret_cast<const char*>(&count), sizeof(count));

		for (int i = 0; i < static_cast<int>(comments.size()); i++)
		{
			const Comment* c = comments[i];
			if (c == nullptr) continue;

			int commentId = c->getCommentId();
			int authorId = c->getAuthorId();
			out.write(reinterpret_cast<const char*>(&commentId), sizeof(commentId));
			out.write(reinterpret_cast<const char*>(&authorId), sizeof(authorId));
			writeString(out, c->getText());
			writeString(out, c->getTimestamp());
		}
		});
}

void FileManager::loadComments(std::vector<Comment*>& comments) const
{
	const fs::path datPath = fs::path(dataFolder) / "comments.dat";
	if (!fs::exists(datPath))
	{
		return;
	}

	std::ifstream in(datPath, std::ios::binary);
	if (!in)
	{
		throw FileCorruptException("Failed to open comments.dat for reading");
	}

	verifyHeader(in);

	uint32_t count = 0;
	in.read(reinterpret_cast<char*>(&count), sizeof(count));
	if (!in)
	{
		throw FileCorruptException("Damaged file: could not read comment count");
	}

	for (uint32_t i = 0; i < count; ++i)
	{
		int commentId = 0;
		int authorId = 0;
		in.read(reinterpret_cast<char*>(&commentId), sizeof(commentId));
		in.read(reinterpret_cast<char*>(&authorId), sizeof(authorId));
		if (!in)
		{
			throw FileCorruptException("Damaged file: unexpected EOF reading comment IDs");
		}

		std::string text = readString(in);
		std::string timestamp = readString(in);

		comments.push_back(new Comment(commentId, authorId, text, timestamp));
	}
}

void FileManager::saveSocialGraph(const SocialGraph& graph) const
{
	writeAtomicBinaryFile(dataFolder, "follows.dat", [&graph](std::ostream& out) {
		const auto& follows = graph.getFollowEdges();
		uint32_t followCount = static_cast<uint32_t>(follows.size());
		out.write(reinterpret_cast<const char*>(&followCount), sizeof(followCount));
		for (int i = 0; i < static_cast<int>(follows.size()); i++)
		{
			int a = follows[i].first;
			int b = follows[i].second;
			out.write(reinterpret_cast<const char*>(&a), sizeof(a));
			out.write(reinterpret_cast<const char*>(&b), sizeof(b));
		}

		const auto& pending = graph.getPendingRequestEdges();
		uint32_t pendingCount = static_cast<uint32_t>(pending.size());
		out.write(reinterpret_cast<const char*>(&pendingCount), sizeof(pendingCount));
		for (int i = 0; i < static_cast<int>(pending.size()); i++)
		{
			int a = pending[i].first;
			int b = pending[i].second;
			out.write(reinterpret_cast<const char*>(&a), sizeof(a));
			out.write(reinterpret_cast<const char*>(&b), sizeof(b));
		}

		const auto& blocked = graph.getBlockedEdges();
		uint32_t blockedCount = static_cast<uint32_t>(blocked.size());
		out.write(reinterpret_cast<const char*>(&blockedCount), sizeof(blockedCount));
		for (int i = 0; i < static_cast<int>(blocked.size()); i++)
		{
			int a = blocked[i].first;
			int b = blocked[i].second;
			out.write(reinterpret_cast<const char*>(&a), sizeof(a));
			out.write(reinterpret_cast<const char*>(&b), sizeof(b));
		}

		const auto& muted = graph.getMutedEdges();
		uint32_t mutedCount = static_cast<uint32_t>(muted.size());
		out.write(reinterpret_cast<const char*>(&mutedCount), sizeof(mutedCount));
		for (int i = 0; i < static_cast<int>(muted.size()); i++)
		{
			int a = muted[i].first;
			int b = muted[i].second;
			out.write(reinterpret_cast<const char*>(&a), sizeof(a));
			out.write(reinterpret_cast<const char*>(&b), sizeof(b));
		}
		});
}

void FileManager::loadSocialGraph(SocialGraph& graph) const
{
	const fs::path datPath = fs::path(dataFolder) / "follows.dat";
	if (!fs::exists(datPath))
	{
		return;
	}

	std::ifstream in(datPath, std::ios::binary);
	if (!in)
	{
		throw FileCorruptException("Failed to open follows.dat for reading");
	}

	verifyHeader(in);

	uint32_t followCount = 0;
	in.read(reinterpret_cast<char*>(&followCount), sizeof(followCount));
	if (!in) throw FileCorruptException("Damaged file: unexpected EOF reading follow count");
	for (uint32_t i = 0; i < followCount; ++i)
	{
		int a = 0, b = 0;
		in.read(reinterpret_cast<char*>(&a), sizeof(a));
		in.read(reinterpret_cast<char*>(&b), sizeof(b));
		if (!in) throw FileCorruptException("Damaged file: unexpected EOF reading follow edge");
		graph.addLoadedFollow(a, b);
	}

	uint32_t pendingCount = 0;
	in.read(reinterpret_cast<char*>(&pendingCount), sizeof(pendingCount));
	if (!in) throw FileCorruptException("Damaged file: unexpected EOF reading pending count");
	for (uint32_t i = 0; i < pendingCount; ++i)
	{
		int a = 0, b = 0;
		in.read(reinterpret_cast<char*>(&a), sizeof(a));
		in.read(reinterpret_cast<char*>(&b), sizeof(b));
		if (!in) throw FileCorruptException("Damaged file: unexpected EOF reading pending edge");
		graph.addLoadedPendingRequest(a, b);
	}

	uint32_t blockedCount = 0;
	in.read(reinterpret_cast<char*>(&blockedCount), sizeof(blockedCount));
	if (!in) throw FileCorruptException("Damaged file: unexpected EOF reading blocked count");
	for (uint32_t i = 0; i < blockedCount; ++i)
	{
		int a = 0, b = 0;
		in.read(reinterpret_cast<char*>(&a), sizeof(a));
		in.read(reinterpret_cast<char*>(&b), sizeof(b));
		if (!in) throw FileCorruptException("Damaged file: unexpected EOF reading blocked edge");
		graph.addLoadedBlock(a, b);
	}

	uint32_t mutedCount = 0;
	in.read(reinterpret_cast<char*>(&mutedCount), sizeof(mutedCount));
	if (!in) throw FileCorruptException("Damaged file: unexpected EOF reading muted count");
	for (uint32_t i = 0; i < mutedCount; ++i)
	{
		int a = 0, b = 0;
		in.read(reinterpret_cast<char*>(&a), sizeof(a));
		in.read(reinterpret_cast<char*>(&b), sizeof(b));
		if (!in) throw FileCorruptException("Damaged file: unexpected EOF reading muted edge");
		graph.addLoadedMute(a, b);
	}
}

void FileManager::saveMessages(const ChatManager& chats) const
{
	writeAtomicBinaryFile(dataFolder, "messages.dat", [&chats](std::ostream& out) {
		const std::vector<Message*>& allMessages = chats.getAllMessages();
		uint32_t count = 0;
		for (const Message* msg : allMessages)
		{
			if (msg != nullptr)
			{
				count++;
			}
		}
		out.write(reinterpret_cast<const char*>(&count), sizeof(count));

		for (const Message* msg : allMessages)
		{
			if (msg == nullptr) continue;

			uint8_t tag = 0;
			std::string typeStr = msg->getType();
			if (typeStr == "PHOTO")
			{
				tag = 1;
			}
			else if (typeStr == "SHARED_POST")
			{
				tag = 2;
			}

			writeRecord(out, tag, *msg);
		}
		});
}

void FileManager::loadMessages(ChatManager& chats) const
{
	const fs::path datPath = fs::path(dataFolder) / "messages.dat";
	if (!fs::exists(datPath))
	{
		return;
	}

	std::ifstream in(datPath, std::ios::binary);
	if (!in)
	{
		throw FileCorruptException("Failed to open messages.dat for reading");
	}

	verifyHeader(in);

	uint32_t count = 0;
	in.read(reinterpret_cast<char*>(&count), sizeof(count));
	if (!in)
	{
		throw FileCorruptException("Damaged file: could not read message count");
	}

	chats.clearAll();

	for (uint32_t i = 0; i < count; ++i)
	{
		uint8_t tag = 0;
		std::string payload;
		readRecord(in, tag, payload);

		Message* msg = createMessage(tag);
		try
		{
			std::istringstream recordStream(payload, std::ios::binary);
			msg->read(recordStream);
			chats.addLoadedMessage(msg);
		}
		catch (...)
		{
			delete msg;
			throw;
		}
	}
}

void FileManager::saveNotifications(const NotificationManager& notifications) const
{
	writeAtomicBinaryFile(dataFolder, "notifications.dat", [&notifications](std::ostream& out) {
		int total = notifications.getTotalCount();
		uint32_t validCount = 0;
		for (int i = 0; i < total; ++i)
		{
			if (notifications.getAt(i) != nullptr)
			{
				validCount++;
			}
		}
		out.write(reinterpret_cast<const char*>(&validCount), sizeof(validCount));

		for (int i = 0; i < total; ++i)
		{
			const Notification* notif = notifications.getAt(i);
			if (notif == nullptr) continue;

			uint8_t tag = 0;
			std::string icon = notif->getIconType();
			if (icon == "comment")
			{
				tag = 1;
			}
			else if (icon == "user")
			{
				tag = 2;
			}

			writeRecord(out, tag, *notif);
		}
		});
}

void FileManager::loadNotifications(NotificationManager& notifications) const
{
	const fs::path datPath = fs::path(dataFolder) / "notifications.dat";
	if (!fs::exists(datPath))
	{
		return;
	}

	std::ifstream in(datPath, std::ios::binary);
	if (!in)
	{
		throw FileCorruptException("Failed to open notifications.dat for reading");
	}

	verifyHeader(in);

	uint32_t count = 0;
	in.read(reinterpret_cast<char*>(&count), sizeof(count));
	if (!in)
	{
		throw FileCorruptException("Damaged file: could not read notification count");
	}

	notifications.clearAll();

	for (uint32_t i = 0; i < count; ++i)
	{
		uint8_t tag = 0;
		std::string payload;
		readRecord(in, tag, payload);

		Notification* notif = createNotification(tag);
		try
		{
			std::istringstream recordStream(payload, std::ios::binary);
			notif->read(recordStream);
			notifications.addNotification(notif);
		}
		catch (...)
		{
			delete notif;
			throw;
		}
	}
}

void FileManager::saveGroups(const std::vector<Group*>& groups) const
{
	writeAtomicBinaryFile(dataFolder, "groups.dat", [&groups](std::ostream& out) {
		uint32_t count = 0;
		for (const Group* g : groups)
		{
			if (g != nullptr)
			{
				count++;
			}
		}
		out.write(reinterpret_cast<const char*>(&count), sizeof(count));

		for (const Group* g : groups)
		{
			if (g == nullptr) continue;
			uint8_t tag = g->getCourseCode().empty() ? 0 : 1;
			writeRecord(out, tag, *g);
		}
		});
}

void FileManager::loadGroups(std::vector<Group*>& groups) const
{
	const fs::path datPath = fs::path(dataFolder) / "groups.dat";
	if (!fs::exists(datPath))
	{
		return;
	}

	std::ifstream in(datPath, std::ios::binary);
	if (!in)
	{
		throw FileCorruptException("Failed to open groups.dat for reading");
	}

	verifyHeader(in);

	uint32_t count = 0;
	in.read(reinterpret_cast<char*>(&count), sizeof(count));
	if (!in)
	{
		throw FileCorruptException("Damaged file: could not read group count");
	}

	for (Group* g : groups)
	{
		delete g;
	}
	groups.clear();

	for (uint32_t i = 0; i < count; ++i)
	{
		uint8_t tag = 0;
		std::string payload;
		readRecord(in, tag, payload);

		if (tag > 1)
		{
			throw FileCorruptException("Damaged file: unknown group type tag");
		}

		Group* group = new Group();
		try
		{
			std::istringstream recordStream(payload, std::ios::binary);
			group->read(recordStream);
			groups.push_back(group);
		}
		catch (...)
		{
			delete group;
			throw;
		}
	}
}