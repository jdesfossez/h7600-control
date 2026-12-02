#include "External.h"
#include "Fixtures.h"
#include "h7600/Sigfile.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using namespace h7600;

// tests/fixtures/handmade/test_pages.sig: hand-written, with one of each kind of knob and menu.
static Sigfile testPages()
{
    auto raw = loadFixture("handmade/test_pages.sig");
    auto sf = parseSigfile(std::string(raw.begin(), raw.end()));
    REQUIRE(sf);
    return *sf;
}

TEST_CASE("sigfile: entries, knobs and parameter ids")
{
    auto sf = testPages();
    CHECK(sf.programName == "Test Pages");
    CHECK(sf.author == "tester");
    CHECK(sf.entries.size() == 16);
    CHECK(sf.knobs.size() == 7);

    auto* mix = sf.findKnob("mix");
    REQUIRE(mix);
    CHECK(mix->kind == KnobKind::PercentKnob);
    CHECK(mix->moduleIndex == 4);
    CHECK(mix->paramId() == "040001");
    CHECK(mix->min == 0);
    CHECK(mix->max == 100);
    CHECK(mix->value == 75);
    CHECK(mix->label() == "mix");
    CHECK(mix->displayValue() == "mix:  75 %");

    auto* trim = sf.findKnob("trim");
    REQUIRE(trim);
    CHECK(trim->paramId() == "050001");
    CHECK(trim->min == -20);
    CHECK(trim->value == -12);

    auto* rate = sf.findKnob("rate");
    REQUIRE(rate);
    CHECK(rate->step == Catch::Approx(0.01));
    CHECK(rate->value == Catch::Approx(0.66));
}

TEST_CASE("sigfile: TEXTKNOB options and SKNOB3 values")
{
    auto sf = testPages();
    auto* sync = sf.findKnob("sync");
    REQUIRE(sync);
    CHECK(sync->kind == KnobKind::TextKnob);
    CHECK(sync->options.size() == 4);
    CHECK(sync->max == 3);
    CHECK(sync->displayValue() == "t_time: 1/8 note");

    auto* time = sf.findKnob("time");
    REQUIRE(time);
    CHECK(time->kind == KnobKind::Knob);
    CHECK(time->paramId() == "0a0001"); // module 10, lower-case hex
    CHECK(time->value == Catch::Approx(299.9954));
    CHECK(time->step == 1);
    CHECK(time->min == 0);
    CHECK(time->max == 2000);
    CHECK(time->displayValue() == "time  :  300 ms");
}

TEST_CASE("multi-line entries and comments (DSP4000 tech note style)")
{
    const char* text =
        "HEAD Hed LMix-out RMix-out \"Universal Matrix\" \"Matrix\" 2 Setup-obj info-obj\n"
        "MENUPAGE Setup \"Operation\" \" Setup\" 7 no-obj MatName-obj FactName-obj no-obj no-obj\n"
        "MatKnob-obj WideKnob-obj\n"
        "TEXTKNOB MatKnob \"%s\" \"shnam\" 3 1 \"Normal L/R\" \"Reverse R/L\"\n"
        "\"Mono sum\" ; a comment\n"
        "KNOB WideKnob \"%2.1f (1 is normal)\" \"shnam\" 0.0000 2.0000 0.1000 1.0000\n"
        "TAIL JayRose\n";
    auto sf = parseSigfile(text);
    REQUIRE(sf);
    CHECK(sf->programName == "Universal Matrix");
    CHECK(sf->entries.size() == 5);
    CHECK(sf->entries[1].tokens.size() == 11);
    auto* m = sf->findKnob("MatKnob");
    REQUIRE(m);
    CHECK(m->options == std::vector<std::string>{ "Normal L/R", "Reverse R/L", "Mono sum" });
    CHECK(m->displayValue() == "Reverse R/L");
    CHECK(sf->findKnob("WideKnob")->moduleIndex == 4);
}

TEST_CASE("non-sigfile text is rejected")
{
    CHECK_FALSE(parseSigfile("hello world"));
}

TEST_CASE("menu pages follow the HEAD menus, depth first")
{
    auto sf = testPages();
    auto pages = sf.pages();
    REQUIRE(pages.size() == 4);
    CHECK(pages[0].title == "main params");
    CHECK(pages[0].tab == "main"); // leading space dropped
    std::vector<std::string> names;
    for (auto i : pages[0].knobs) names.push_back(sf.knobs[i].name);
    CHECK(names == std::vector<std::string>{ "mix", "trim", "rate" });
    CHECK(pages[1].tab == "time");
    CHECK(pages[1].knobs.size() == 2);
    CHECK(sf.knobs[pages[1].knobs[0]].kind == KnobKind::TextKnob);
    // HMENUPAGE: title and tab sit after three extra arguments.
    CHECK(pages[2].title == "expert params");
    CHECK(pages[2].tab == "expert");
    CHECK(pages[2].knobs.size() == 1);
    // A knob on no menu page lands on a final "other" page.
    CHECK(pages[3].tab == "other");
    CHECK(sf.knobs[pages[3].knobs.at(0)].name == "spare");
    // Every knob is placed exactly once.
    std::size_t total = 0;
    for (auto& p : pages) total += p.knobs.size();
    CHECK(total == sf.knobs.size());
}

TEST_CASE("value text and quantize")
{
    auto sf = testPages();
    auto& rate = *sf.findKnob("rate");
    CHECK(valueText(rate, 0.661) == "0.66");
    CHECK(valueText(rate, 500) == "100.00");
    auto& mix = *sf.findKnob("mix");
    CHECK(valueText(mix, 49.6) == "50");
    auto& trim = *sf.findKnob("trim");
    CHECK(valueText(trim, -12.2) == "-12");
    CHECK(valueText(trim, 5) == "0");
    CHECK(quantize(trim, -25) == -20);
}

// Formats come from the unit: anything but one numeric conversion must not
// reach printf (a stray %s or %n would be undefined behaviour).
TEST_CASE("Knob formats are applied safely")
{
    Knob k;
    k.kind = KnobKind::PercentKnob;
    k.value = 42.5;
    k.format = "wet level: %3.0f %%";
    CHECK(k.displayValue() == "wet level:  42 %");
    k.format = "rate1:% 6.2f Hz";
    CHECK(k.displayValue() == "rate1: 42.50 Hz");
    k.format = "count: %d";
    CHECK(k.displayValue() == "count: 43");
    k.format = "bad: %s";
    CHECK(k.displayValue() == "bad: 42.5");
    k.format = "two: %f %f %n";
    CHECK(k.displayValue() == "two: 42.500000 %f %n");
    k.format = "no conversion";
    CHECK(k.displayValue() == "no conversion");
    k.format = "huge: %999999999.0f";
    CHECK(k.displayValue() == "huge: 42.5");
}

TEST_CASE("knob mismatches: what the unit ignored")
{
    auto sf = testPages(); // mix 75, trim -12
    auto none = knobMismatches(sf, { { "040001", "75" }, { "050001", "-12" } });
    CHECK(none.empty());
    auto m = knobMismatches(sf, { { "040001", "50" }, { "ff0001", "1" } });
    REQUIRE(m.size() == 1);
    CHECK(m[0].knob->name == "mix");
    CHECK(m[0].sent == "50");
}

// ---- With sigfiles read from a unit (not in the repository, see External.h) -----------------

TEST_CASE("Data folder: every sigfile parses and places each knob on one page")
{
    auto files = externalSigfiles();
    if (files.empty()) SKIP("no sigfiles (set H7600_DATA_DIR)");
    for (auto& f : files)
    {
        INFO(f.filename().string());
        auto t = sigfileText(f);
        REQUIRE(t);
        auto sf = parseSigfile(*t);
        REQUIRE(sf);
        CHECK_FALSE(sf->programName.empty());
        std::size_t total = 0;
        for (auto& p : sf->pages()) total += p.knobs.size();
        CHECK(total == sf->knobs.size());
    }
}

// Values as the unit's LCD shows them for the factory presets, at their stored settings.
TEST_CASE("Data folder: 513 Ducked Delays reads as on the LCD")
{
    auto t = factorySigfileText("Ducked Delays");
    if (! t) SKIP("Ducked Delays not in the data folder (set H7600_DATA_DIR)");
    auto sf = *parseSigfile(*t);
    CHECK(sf.author == "sdg");
    auto* sync = sf.findKnob("dly_1");
    REQUIRE(sync);
    CHECK(sync->kind == KnobKind::TextKnob);
    CHECK(sync->options.size() == 28);
    CHECK(sync->displayValue() == "t_delay1: 1/8 note");
    auto* d1 = sf.findKnob("dly1");
    REQUIRE(d1);
    CHECK(d1->displayValue() == "delay1  :  300 ms");
    CHECK(d1->max == 2000);
    auto pages = sf.pages();
    REQUIRE(pages.size() >= 2);
    CHECK(pages[0].tab == "delay");
    CHECK(pages[1].tab == "ducking");
}

TEST_CASE("Data folder: 4210 Ambience reads as on the LCD")
{
    auto t = factorySigfileText("Ambience");
    if (! t) SKIP("Ambience not in the data folder (set H7600_DATA_DIR)");
    auto sf = *parseSigfile(*t);
    auto* decay = sf.findKnob("rdcy1");
    REQUIRE(decay);
    CHECK(decay->step == Catch::Approx(0.01));
    CHECK(decay->max == 1000);
    CHECK(decay->displayValue() == "decay :    1.00 sec");
    auto pages = sf.pages();
    REQUIRE(pages.size() == 2);
    CHECK(pages[0].tab == "ambient");
    CHECK(pages[0].knobs.size() == 16);
    CHECK(pages[1].title == "expert params");
    CHECK(pages[1].knobs.size() == 8);
}
