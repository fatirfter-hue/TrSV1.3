#include "synthesis/DnniReader.h"

#include <iostream>
#include <stdexcept>

using sv::synthesis::DnniReader;

void require(bool condition, const juce::String& message)
{
    if (!condition)
    {
        throw std::runtime_error(message.toStdString());
    }
}

juce::MemoryBlock decode(const juce::var& fixture, const char* field)
{
    juce::MemoryBlock result;
    result.loadFromHexString(fixture[field].toString());
    return result;
}

void verify(const DnniReader& reader, std::uint32_t version)
{
    require(reader.getVersion() == version, "Wrong inner model version");
    const auto& nodes = reader.getNodes();
    require(nodes.size() == 2, "Wrong node count");
    require(nodes[0].type == "cmpu0" && nodes[0].children == std::vector<std::size_t>{1}, "Wrong root");
    require(nodes[1].type == "prim1", "Wrong vector type");
    std::vector<float> values;
    const auto result = reader.readFloatVector(1, values);
    require(result.wasOk(), result.getErrorMessage());
    require(values == std::vector<float>{-1.25f, 2.5f, 0.0f}, "Wrong decrypted vector values");
}

int main(int argc, char** argv)
{
    try
    {
        require(argc == 2, "Expected fixture path");
        const auto fixtures = juce::JSON::parse(juce::File(argv[1]));
        const auto* valid = fixtures["valid"].getArray();
        const auto* invalid = fixtures["invalid"].getArray();
        require(valid != nullptr && valid->size() == 2 && invalid != nullptr && invalid->size() == 15, "Invalid fixtures");
        DnniReader reader;
        for (const auto& fixture : *valid)
        {
            for (const auto* field : {"plaintext", "encrypted"})
            {
                const auto result = reader.load(decode(fixture, field));
                require(result.wasOk(), fixture["name"].toString() + ": " + result.getErrorMessage());
                verify(reader, static_cast<std::uint32_t>(static_cast<int>(fixture["version"])));
            }
        }
        for (const auto& fixture : *invalid)
        {
            const auto result = reader.load(decode(fixture, "encrypted"));
            require(result.failed(), "Accepted invalid fixture: " + fixture["name"].toString());
            verify(reader, 2);
        }
        std::cout << "DNNI reader fixtures passed\n";
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
