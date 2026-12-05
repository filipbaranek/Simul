#include <simul/protocol/identifiers/types.hpp>

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>

using simul::protocol::MemberInfo;
using simul::protocol::ObjectId;
using simul::protocol::ObjectRef;
using simul::protocol::TargetAccess;

TEST_CASE("ObjectIds are equal only when both parts are")
{
    CHECK(ObjectId{1, 5} == ObjectId{1, 5});
    CHECK(ObjectId{1, 5} != ObjectId{1, 6});
    CHECK(ObjectId{1, 5} != ObjectId{2, 5});
    CHECK(ObjectId{} == ObjectId{0, 0});
}

TEST_CASE("ObjectIds are ordered by origin, then by local counter")
{
    CHECK(ObjectId{1, 9} < ObjectId{2, 0});
    CHECK(ObjectId{1, 5} < ObjectId{1, 6});
    CHECK(ObjectId{3, 0} > ObjectId{2, 100});

    std::vector<ObjectId> ids{{2, 1}, {1, 7}, {2, 0}, {1, 3}};
    std::ranges::sort(ids);
    CHECK(ids == std::vector<ObjectId>{{1, 3}, {1, 7}, {2, 0}, {2, 1}});
}

TEST_CASE("ObjectId works as an unordered_map key")
{
    std::unordered_map<ObjectId, std::string> names{};
    names[{1, 1}] = "cube";
    names[{1, 2}] = "sphere";
    names[{2, 1}] = "cone";
    names[{1, 1}] = "renamed cube";

    REQUIRE(names.size() == 3);
    CHECK(names.at({1, 1}) == "renamed cube");
    CHECK(names.at({2, 1}) == "cone");
    CHECK_FALSE(names.contains({3, 1}));
}

TEST_CASE("ObjectId hash depends on which part holds which value")
{
    const std::hash<ObjectId> hash{};
    CHECK(hash({1, 2}) != hash({2, 1}));
    CHECK(hash({0, 1}) != hash({1, 0}));
    CHECK(hash({7, 7}) == hash({7, 7}));
}

TEST_CASE("ObjectRef and MemberInfo compare all fields")
{
    const ObjectRef ref{{1, 2}, TargetAccess::Modify, 4};
    CHECK(ref == ObjectRef{{1, 2}, TargetAccess::Modify, 4});
    CHECK(ref != ObjectRef{{1, 2}, TargetAccess::Delete, 4});
    CHECK(ref != ObjectRef{{1, 2}, TargetAccess::Modify, 5});

    const MemberInfo member{7, "Alice", 0xff0000ff};
    CHECK(member == MemberInfo{7, "Alice", 0xff0000ff});
    CHECK(member != MemberInfo{7, "Alice", 0x00ff00ff});
}

TEST_CASE("an ObjectRef defaults to creating with version 0")
{
    const ObjectRef ref{};
    CHECK(ref.id == ObjectId{});
    CHECK(ref.access == TargetAccess::Create);
    CHECK(ref.version == 0);
}
