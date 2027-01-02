// Keyed UI localization (base/ui_text.*): config parsing, table completeness,
// placeholder parity, non-translation of user values, context disambiguation, and plurals.

#include "test_framework.h"

#include "gt4r/base/ui_text.h"

using namespace gt4r;
using ui_text::Key;
using ui_text::Lang;

namespace {

struct LangGuard {
    Lang saved = ui_text::current();
    ~LangGuard() { ui_text::set(saved); }
};

} // namespace

TEST(ui_text_parse_and_table_integrity) {
    CHECK(ui_text::parse_lang("") == Lang::En);
    CHECK(ui_text::parse_lang("en") == Lang::En);
    CHECK(ui_text::parse_lang("unknown") == Lang::En);
    CHECK(ui_text::parse_lang("es") == Lang::Es);
    CHECK(ui_text::parse_lang("ES") == Lang::Es);
    CHECK(ui_text::parse_lang("Spanish") == Lang::Es);
    CHECK(ui_text::parse_lang("Español") == Lang::Es);

    CHECK(std::string_view(ui_text::lang_code(Lang::En)) == "en");
    CHECK(std::string_view(ui_text::lang_code(Lang::Es)) == "es");
    CHECK(std::string_view(ui_text::lang_native_name(Lang::En)) == "English");
    CHECK(std::string_view(ui_text::lang_native_name(Lang::Es)) == "Español");

    CHECK(ui_text::key_count() > 250);
    for (size_t i = 0; i < ui_text::key_count(); ++i) {
        const Key k = Key(i);
        CHECK(!ui_text::text(Lang::En, k).empty());
        CHECK(!ui_text::text(Lang::Es, k).empty());
        CHECK(ui_text::placeholders_match(k));
    }
}

TEST(ui_text_placeholders_and_user_values_untouched) {
    LangGuard guard;

    ui_text::set(Lang::En);
    CHECK(ui_text::text(Key::HubPlay) == "Play");
    CHECK(ui_text::fmt(Key::CommonAutoValue, {{"value", "4x MSAA"}}) == "Automatic (4x MSAA)");
    CHECK(ui_text::plural(0, Key::CommonCountActiveOne, Key::CommonCountActiveMany) == "0 active");

    ui_text::set(Lang::Es);
    CHECK(ui_text::text(Key::HubPlay) == "Jugar");
    CHECK(ui_text::text(Key::SettingsTitle) == "Ajustes");
    CHECK(ui_text::text(Key::SettingsTabLanguage) == "Idioma");
    CHECK(ui_text::text(Key::ViewsAutoGhost) == "Fantasma automático");

    // Context disambiguation: identical English words ("On" / "Off") can carry
    // distinct masculine/feminine translations by explicit key.
    CHECK(ui_text::text(Key::CommonOff) == "Desactivado");
    CHECK(ui_text::text(Key::CommonOffFem) == "Desactivada");
    CHECK(ui_text::text(Key::CommonOn) == "Activado");
    CHECK(ui_text::text(Key::CommonOnFem) == "Activada");

    // Placeholders pass user-supplied or technical values through completely unchanged,
    // never translating English words inside arguments and never recursively expanding braces.
    CHECK(ui_text::fmt(Key::CommonAutoValue, {{"value", "4x MSAA"}}) == "Automático (4x MSAA)");
    CHECK(ui_text::fmt(Key::CommonAutoValue, {{"value", "Play"}}) == "Automático (Play)");
    CHECK(ui_text::fmt(Key::CamDeleteBody, {{"name", "Play {name}"}}) == "Se eliminará \"Play {name}\".");
    CHECK(ui_text::fmt(Key::ModsRemoveTitle, {{"name", "Original"}}) == "¿Quitar Original?");
    CHECK(ui_text::fmt(Key::AudioDeviceNotConnected, {{"device", "Play Audio"}}) == "Play Audio (no conectado)");
    CHECK(ui_text::fmt(Key::DisplayDynamicResLoweredNow, {{"percent", "85%"}}) ==
          "Se reduce si la GPU va justa (ahora 85%)");
    CHECK(ui_text::fmt(Key::TouchPercentOfScreen, {{"percent", "20 %"}}) == "20 % de la pantalla");
    CHECK(ui_text::fmt(Key::TouchDegrees, {{"degrees", "35"}}) == "35 grados");

    // Button prompt tokens ({L1}, {R1}, {Triangle}) remain intact when not in args.
    CHECK(ui_text::text(Key::AudioShowTrackPauseOn) == "Activado ({L1} / {R1} para saltar)");
    CHECK(ui_text::text(Key::FooterNextSectionKey) == "   {L1|Tab} Siguiente sección");

    // Plurals.
    CHECK(ui_text::plural(0, Key::CommonCountActiveOne, Key::CommonCountActiveMany) == "0 activos");
    CHECK(ui_text::plural(1, Key::CommonCountActiveOne, Key::CommonCountActiveMany) == "1 activo");
    CHECK(ui_text::plural(3, Key::CommonCountActiveOne, Key::CommonCountActiveMany) == "3 activos");
}
