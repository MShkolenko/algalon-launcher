// Run the real client preparation routine only on a fresh synthetic game tree.
#include "forever-launcher.cpp"
#include <cassert>
#include <cstdio>

int wmain() {
    wchar_t cwd[MAX_PATH];
    DWORD len = GetTempPathW(MAX_PATH, cwd);
    assert(len && len < MAX_PATH);
    wstr root = wstr(cwd) + L"test-addons-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
    wstr product = root + L"\\_forever_", own = product + OWN_SUFFIX, why;
    wstr const rel = L"\\Interface\\AddOns\\", marker = own + L"\\" REALM_ID L"-client.txt";
    auto dir = [](const wstr& path) { assert(CreateDirectoryW(path.c_str(), nullptr)); };
    auto prepare = [&]() { assert(prepare_own_client(root, product, L"Wow.exe", why) == own); };
    auto expect = [](const wstr& path, const std::string& msg) {
        std::string s;
        assert(read_file(path, s) && s == msg);
    };
    dir(root);
    dir(product);
    assert(write_file(root + L"\\.build.info", "initial"));
    assert(write_file(product + L"\\Wow.exe", "game"));
    assert(write_file(product + L"\\Wow_loader.dll", "loader"));
    prepare();
    assert(!exists(own + L"\\Interface\\AddOns"));
    assert(delete_own(own, own));
    dir(product + L"\\Interface");
    dir(product + rel);
    assert(write_file(product + L"\\Interface\\game.blp", "art"));
    assert(write_file(product + rel + L"changed.lua", "initial"));
    assert(write_file(product + rel + L"removed.lua", "default"));
    prepare();
    expect(own + rel + L"changed.lua", "initial");
    assert(write_file(marker, to_utf8(build_key(root, product, nullptr, true))));
    assert(write_file(own + L"\\WTF\\Algalon.wtf", "private"));
    assert(write_file(own + rel + L"changed.lua", "local"));
    assert(DeleteFileW((own + rel + L"removed.lua").c_str()));
    dir(own + rel + L"\u0411\u043e\u0442");
    assert(write_file(own + rel + L"\u0411\u043e\u0442\\Bot.lua", "retained"));
    prepare();
    expect(marker, to_utf8(build_key(root, product)));
    assert(!exists(own + L".old"));
    assert(write_file(own + rel + L"private.lua", "user addon"));
    prepare();
    assert(!exists(own + L".old"));
    expect(own + rel + L"private.lua", "user addon");
    assert(write_file(product + rel + L"changed.lua", "official update"));
    prepare();
    assert(!exists(own + L".old"));
    assert(write_file(own + L"\\Interface\\game.blp", "wrong game asset"));
    wstr file = own + rel + L"\u0411\u043e\u0442\\Bot.lua";
    HANDLE locked = CreateFileW(file.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(locked != INVALID_HANDLE_VALUE);
    assert(prepare_own_client(root, product, L"Wow.exe", why).empty());
    CloseHandle(locked);
    assert(!exists(own + L".old"));
    expect(file, "retained");
    prepare();
    assert(exists(own + L".old"));
    expect(own + L"\\Interface\\game.blp", "art");
    assert(write_file(root + L"\\.build.info", "refresh"));
    prepare();
    prepare();
    expect(file, "retained");
    expect(own + rel + L"private.lua", "user addon");
    expect(own + rel + L"changed.lua", "local");
    expect(own + L"\\WTF\\Algalon.wtf", "private");
    assert(!exists(own + rel + L"removed.lua"));
    expect(product + rel + L"changed.lua", "official update");
    expect(product + rel + L"removed.lua", "default");
    assert(!exists(product + rel + L"\u0411\u043e\u0442"));
    // A previous copy is the only recovery source after an interrupted swap.
    wstr old = own + L".old";
    assert(delete_own(old, own) && MoveFileW(own.c_str(), old.c_str()));
    assert(prepare_own_client(root, product, L"Wow.exe", why).empty());
    expect(old + rel + L"\u0411\u043e\u0442\\Bot.lua", "retained");
    assert(MoveFileW(old.c_str(), own.c_str()));
    // A client shipped without Interface must not cause endless rebuilds.
    assert(delete_tree_in(product + L"\\Interface", root));
    prepare();
    expect(file, "retained");
    assert(delete_own(old, own));
    prepare();
    assert(!exists(old));
    // Removing the entire tree must survive even when official addons return.
    assert(delete_tree_in(own + L"\\Interface\\AddOns", root));
    dir(product + L"\\Interface");
    dir(product + rel);
    assert(write_file(product + rel + L"default.lua", "new"));
    assert(write_file(root + L"\\.build.info", "next"));
    prepare();
    assert(!exists(own + L"\\Interface\\AddOns"));
    expect(product + rel + L"default.lua", "new");
    assert(delete_tree_in(root, root));
    puts("PASS seed, v2 adoption, edits, removal, locked source, UI asset repair, game update, WTF and official isolation");
    return 0;
}
