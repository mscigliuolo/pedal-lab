#pragma once
#include <juce_core/juce_core.h>

// Cartella temporanea propria di ogni processo di test (CTest li esegue in parallelo), eliminata alla fine.
namespace testdir
{
struct Root
{
    juce::File dir = juce::File::createTempFile("pedallab_tests");
    Root() { dir.createDirectory(); }
    ~Root() { dir.deleteRecursively(); }
};
inline juce::File root()
{
    static Root r;
    return r.dir;
}
} // namespace testdir
