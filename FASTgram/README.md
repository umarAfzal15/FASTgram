# FASTgram: C++17 & Raylib Campus Social Platform

FASTgram is a desktop-focused campus social media platform engineered in modern C++17 using Raylib for graphics and user interface rendering. Developed specifically for the FAST-NUCES Islamabad academic ecosystem, the application combines traditional social networking features (such as photo sharing, threaded comments, and real-time messaging) with university-specific tools like roll number verification, notice boards, lost-and-found listings, study groups, society management, and engagement badges.

## 1. Project Overview & Technical Architecture

The application is built around a centralized 480x820 pixel application frame designed to simulate a desktop mobile experience. The UI container supports dynamic window resizing down to a minimum resolution of 360x640 pixels while keeping the central canvas aligned.

The project strictly follows a 5-layer decoupled architecture to ensure clear separation of concerns, testability, and zero circular dependencies:

1. **Core Layer (`src/core/`):** Fundamental utility classes, theme management, custom time formatting, roll number parser, logger components, and exception classes.
2. **Models Layer (`src/models/`):** Domain entities including polymorphic `Account` types (`Student`, `Faculty`, `Society`, `Admin`), `Post` types (`TextPost`, `PhotoPost`, `CarouselPost`, `PollPost`, `NoticePost`, `LostFoundPost`), `Comment`, `Message`, `Notification`, `Group`, and `Badge`.
3. **Services Layer (`src/services/`):** Business logic managers (`UserManager`, `PostManager`, `ChatManager`, `SocialGraph`, `SearchEngine`, `PostFactory`, `FileManager`, `TextFileManager`, `SampleDataSeeder`) that process interactions and manage object lifecycles.
4. **UI Widgets (`src/ui/widgets/`):** Reusable graphical components such as `Button`, `TextBox`, `ScrollView`, `Avatar`, `Toast`, and `Modal`.
5. **UI Screens (`src/ui/screens/`):** Top-level screen views managed by `ScreenManager`, including `LoginScreen`, `SignUpScreen`, `MainShellScreen`, `HomeScreen`, `ExploreScreen`, `NewPostScreen`, `PostDetailScreen`, `ProfileScreen`, `PeopleListScreen`, `ChatScreen`, `NotificationScreen`, `CampusScreen`, `SocietyScreen`, and `SettingsScreen`.

## 2. Implemented Features & Core Functional Modules

### Accounts, Authentication & Pre-Loaded Campus Data
- **Account Hierarchy:** Abstract base `Account` class with derived classes for `Student`, `Faculty`, `Society`, and `Admin`. Each class enforces role-based permissions (e.g., official notice posting reserved for Faculty, Admin, and Society accounts).
- **Roll Number Validation:** Enforces strict FAST-NUCES roll number format checks (e.g., `25I-0671`) on student registration.
- **Session Control & Seed Data:** Centralized `Session` manager tracking logged-in user state, paired with `SampleDataSeeder` to automatically populate realistic FAST-NUCES Islamabad accounts, posts, follows, groups, and chat threads on first launch.

### Campus Modules, Search & Messaging
- **Campus Boards & Groups:** Dedicated `NoticePost` announcements, `LostFoundPost` items with claim tracking, and course study `Group` memberships inside `CampusScreen` and `SocietyScreen`.
- **Search & Hashtag Discovery:** Live case-insensitive prefix and substring search across usernames, display names, roll numbers, captions, and `#hashtag` indexes (`data/tags.txt`) via `SearchEngine` and `ExploreScreen`.
- **Direct Messaging & PracticeBot:** 1-on-1 conversations, message requests, and an automated campus/OOP helper (`PracticeBot`).

### Desktop UI Engine & Keyboard Shortcuts
- **Custom Immediate-Mode Rendering:** Built directly on Raylib 5.x primitives (`DrawRectangleRounded`, scissor-clipped `ScrollView`, procedural vector icons, and runtime Light/Dark `Theme` switching) inside a centered 480px column responsive down to 360x640.
- **Global Shortcuts:**
  - `Esc`: Close active modal or pop detail screen
  - `Ctrl + N`: Jump directly to Create New Post screen
  - `F11`: Toggle fullscreen / windowed mode
  - `F1`: Toggle on-screen keyboard shortcut & layout guide overlay

### Persistence & File Integrity
- **Binary Serialization:** All 7 core stores (`users.dat`, `posts.dat`, `comments.dat`, `follows.dat`, `messages.dat`, `notifications.dat`, `groups.dat`) serialize via `BinaryIO` using `FTG1` magic headers, format versioning, and atomic temp-file + `std::filesystem::rename` swaps.
- **Startup Integrity & Text Indexes:** `FileManager` startup checks validate magic headers and record integrity (`FileCorruptException`), while `TextFileManager` maintains `data/tags.txt`, `data/reports.txt`, `data/config.txt`, and `data/activity.log`.

## 3. Pre-Loaded Sample Login Credentials

On first launch (when `data/users.dat` does not exist yet), `SampleDataSeeder` populates the following accounts:

| Role | Username | Password | Details |
| :--- | :--- | :--- | :--- |
| **Student 1** | `bilal_cs` | `Fast@1234` | Roll No: `25I-0671` |
| **Student 2** | `ayesha_ai` | `Fast@1234` | Roll No: `24I-1142` |
| **Faculty** | `dr_kamran` | `Fast@1234` | Can post official Notices |
| **Society** | `fast_computing` | `Fast@1234` | Verified Society badge |
| **Admin** | `admin_isb` | `Admin@1234` | Full campus moderation |
| **Assistant** | `practicebot` | `Bot@1234` | Built-in campus/OOP chat bot |

## 4. Directory & File Structure

```text
FASTgram/
├── data/                       # Storage for binary .dat files, indices, logs, and configs
│   ├── activity.log            # Human-readable append-only event log
│   ├── config.txt              # Application startup configuration
│   └── tags.txt                # Hashtag-to-post-ID search index
├── images/                     # Post and avatar media assets
├── resources/                  # Fonts (LexendDeca.ttf, Roboto.ttf) and UI assets
├── src/
│   ├── app/                    # Main loop and Application initialization class
│   ├── core/                   # Utilities: Theme, Logger, Time, RollNumber, Exceptions, Session
│   ├── models/                 # Domain objects: Account, Post, Comment, Message, Group, Badge
│   ├── services/               # Logic engines: UserManager, PostManager, ChatManager, SearchEngine, SampleDataSeeder
│   └── ui/                     # Graphical interface layer
│       ├── screens/            # Screen views: Login, MainShell, Home, Explore, Campus, Chat, Settings
│       └── widgets/            # Components: Button, TextBox, ScrollView, Modal, Toast
├── FASTgram.sln                # Visual Studio 2022 Solution File
├── README.md                   # Project Overview, Credentials & Manual
└── CREDITS.txt                 # Library, font & asset copyright declarations