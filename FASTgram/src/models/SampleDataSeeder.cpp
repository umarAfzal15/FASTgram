#include "SampleDataSeeder.h"
#include "services/TextFileManager.h"
#include "models/Account.h"
#include "models/TextPost.h"
#include "models/PhotoPost.h"
#include "models/CarouselPost.h"
#include "models/PollPost.h"
#include "models/NoticePost.h"
#include "models/LostFoundPost.h"
#include <vector>
#include <string>

bool SampleDataSeeder::seedIfEmpty(UserManager& users,
    PostManager& posts,
    SocialGraph& graph,
    ChatManager* chatManager,
    std::vector<Group>* groups) {
    if (!users.getAllAccounts().empty()) {
        return false;
    }

    // 1. Seed 6 realistic FAST-NUCES Islamabad accounts across all roles
    users.registerStudent("bilal_cs", "Bilal Tariq", "Fast@1234", "25I-0671");
    users.registerStudent("ayesha_ai", "Ayesha Noor", "Fast@1234", "24I-1142");
    users.registerStaffOrSociety(AccountType::Faculty, "dr_kamran", "Dr. Kamran Malik", "Fast@1234");
    users.registerStaffOrSociety(AccountType::Society, "fast_computing", "FAST Computing Society", "Fast@1234");
    users.registerStaffOrSociety(AccountType::Admin, "admin_isb", "FAST ISB Admin", "Admin@1234");
    users.registerStaffOrSociety(AccountType::Society, "practicebot", "PracticeBot", "Bot@1234");

    Account* bilal = users.findByUsername("bilal_cs");
    Account* ayesha = users.findByUsername("ayesha_ai");
    Account* kamran = users.findByUsername("dr_kamran");
    Account* fcs = users.findByUsername("fast_computing");
    Account* admin = users.findByUsername("admin_isb");
    Account* bot = users.findByUsername("practicebot");

    int bilalId = bilal ? bilal->getId() : 1;
    int ayeshaId = ayesha ? ayesha->getId() : 2;
    int kamranId = kamran ? kamran->getId() : 3;
    int fcsId = fcs ? fcs->getId() : 4;
    int adminId = admin ? admin->getId() : 5;
    int botId = bot ? bot->getId() : 6;

    // 2. Seed campus follow relationships
    graph.follow(bilalId, ayeshaId, false);
    graph.follow(ayeshaId, bilalId, false);
    graph.follow(bilalId, kamranId, false);
    graph.follow(bilalId, fcsId, false);
    graph.follow(ayeshaId, fcsId, false);
    graph.follow(ayeshaId, adminId, false);
    graph.follow(bilalId, botId, false);

    // 3. Seed 8 diverse posts across every Post subclass
    TextPost* p1 = new TextPost(
        bilalId,
        "Wrapped up polymorphism and binary file persistence for our OOP semester project! #fastnuces #oop #cpp"
    );
    p1->toggleLike(ayeshaId);
    p1->toggleLike(kamranId);
    posts.addPost(p1);

    PhotoPost* p2 = new PhotoPost(
        ayeshaId,
        "Morning view outside C-Block before Data Structures lecture #campus #fastnuces",
        "images/campus_cblock.png"
    );
    p2->toggleLike(bilalId);
    p2->toggleLike(fcsId);
    posts.addPost(p2);

    std::vector<std::string> carouselImages = {
        "images/hackathon_1.png",
        "images/hackathon_2.png"
    };
    CarouselPost* p3 = new CarouselPost(
        fcsId,
        "Highlights from NASCON Speed Programming & UI/UX Showcase! #fastnuces #nascon #campus",
        carouselImages
    );
    p3->toggleLike(bilalId);
    p3->toggleLike(ayeshaId);
    p3->toggleLike(kamranId);
    posts.addPost(p3);

    std::vector<std::string> pollOptions = {
        "C-Block Lab 3",
        "Library Discussion Room",
        "Dhabba Courtyard"
    };
    PollPost* p4 = new PollPost(
        bilalId,
        "Help decide our sprint venue! #campus #oop",
        "Best spot on campus for group project sprints?",
        pollOptions
    );
    p4->vote(bilalId, 0);
    p4->vote(ayeshaId, 1);
    posts.addPost(p4);

    NoticePost* p5 = new NoticePost(
        kamranId,
        "CS1004 Project Evaluation Schedule",
        "CS1004 OOP Project Evaluations will be held in C-Block Labs 1-4. Bring working executables and UML diagrams. #notice #oop #fastnuces"
    );
    p5->toggleLike(bilalId);
    p5->toggleLike(ayeshaId);
    posts.addPost(p5);

    NoticePost* p6 = new NoticePost(
        adminId,
        "Extended Finals Library Hours",
        "Main Auditorium and Library timings extended until 9:00 PM during finals week. #notice #campus"
    );
    posts.addPost(p6);

    LostFoundPost* p7 = new LostFoundPost(
        ayeshaId,
        "Black 65W Dell Laptop Charger",
        "C-Block Auditorium",
        "Found near C-Block Auditorium after the 2 PM slot. Contact ayesha_ai or C-Block Reception. #lostfound #campus"
    );
    p7->toggleLike(bilalId);
    posts.addPost(p7);

    LostFoundPost* p8 = new LostFoundPost(
        bilalId,
        "Blue FAST Lanyard + 32GB USB",
        "Main Cafe / Parking Walkway",
        "Lost near Cafe walkway. Please DM bilal_cs (25I-0671) if found! #lostfound #fastnuces"
    );
    posts.addPost(p8);

    // 4. Rebuild data/tags.txt index from seeded posts
    std::vector<Post*> allPublic = posts.getPublicPosts(users);
    TextFileManager::rebuildTagsIndex(allPublic);

    // 5. Seed study groups if container is provided
    if (groups) {
        Group oopGroup("OOP Project Sprint Team", "CS1004", "Batch 25 study & sprint coordination", bilalId);
        oopGroup.join(ayeshaId);
        oopGroup.join(kamranId);
        groups->push_back(oopGroup);

        Group fcsGroup("FAST Computing Society", "FCS-ISB", "Official tech talks, hackathons, and workshops", fcsId);
        fcsGroup.join(bilalId);
        fcsGroup.join(ayeshaId);
        groups->push_back(fcsGroup);
    }

    // 6. Seed starter direct messages if ChatManager is provided
    if (chatManager) {
        chatManager->sendTextMessage(bilalId, ayeshaId, "2026-11-29 10:15", "Hey Ayesha! Ready for the OOP evaluation?");
        chatManager->sendTextMessage(ayeshaId, bilalId, "2026-11-29 10:17", "Yes! Just finished testing the Explore search filters.");
        chatManager->sendTextMessage(botId, bilalId, "2026-11-29 10:20", "Welcome to FASTgram! Ask me anything about campus schedules, OOP, or C++.");
    }

    return true;
}