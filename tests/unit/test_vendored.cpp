// CHESTITKA! / PROSTOR? moraju ostati neizmijenjeni (spec): provjera da fajlovi postoje i da su uključivi.
// Hash provjeru radi CTest `vendored_fx_unmodified` (sha256sum -c), da test ne zavisi od SHA implementacije.
#include <catch2/catch_test_macros.hpp>

#include <chestitka/GranularEngine.h>
#include <prostor/ProstorEngine.h>

TEST_CASE ("vendored: originalni engine-i se kompajliraju bez izmjena", "[fx][vendored]")
{
    SUCCEED();
}
