// Runs the shipped candidate-query engine against a real SQLite database.
//
// This is the one part of the duplicate pipeline that can be tested properly off Windows:
// the engine binds sqlite3 at run time through sqlite-dynamic.h, so pointing that binder
// at libsqlite3.so instead of sqlite3.dll gives the genuine article. The database is built
// by tests/make_test_db.py with the real images schema, and the reference answer is
// produced by the self-join the engine replaced - run here through the same sqlite3.
//
// What must hold, and what a naive ordered scan gets wrong:
//   - the same images in the same groups as the self-join, including the rule that a row
//     with a NULL in any grouping column is not a candidate at all;
//   - COLLATE NOCASE columns (imgfile, imgpixfmt) group case-insensitively;
//   - fingerprints and hashes come back decoded and attached to the right rows;
//   - the paths and metadata AHK reads back match the database row for row;
//   - a keep-mask drops rows and re-cuts the groups around them.
//
// written by Marius Șucan with Claude Opus 5

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <chrono>
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <array>
#include <emmintrin.h>
#include <windows.h>             // tests/shim/windows.h, via -Ishim

#define DLL_API extern "C"
#define DLL_CALLCONV
#define QPV_FORCEINLINE inline __attribute__((always_inline))

__attribute__((unused)) static void fnOutputDebug(std::string s) {
    if (getenv("QPV_TEST_VERBOSE")) printf("    [dbg] %s\n", s.c_str());
}
#define QPV_DBG(...) fnOutputDebug(__VA_ARGS__)

#include "../lib/sqlite-dynamic.h"   // verbatim, the shipped run-time binder
#include "header_extract.h"      // verbatim from dupes-search.h

// three literal declarations from dupes-search.h, outside the sliced region
const double div2sz = sqrt(2.0 / 32.0);
std::array<double, 1025> DCTcoeffs;

#include "dct_extract.cpp"       // verbatim: calculateDCT + calcPHashAlgo, for pHash
#include "block_extract.cpp"     // verbatim from dupes-search.h: the sweep
#include "query_extract.cpp"     // verbatim from dupes-search.h: the query engine

// ---- helpers -------------------------------------------------------------------------

static int failures = 0;
static void check(bool ok, const char *what) {
    printf("    %-62s %s\n", what, ok ? "ok" : "FAILED");
    if (!ok) failures++;
}

static std::wstring widen(const std::string &s) {
    std::wstring w;
    for (size_t i = 0; i < s.size(); i++) w.push_back((wchar_t)(unsigned char)s[i]);
    return w;
}

// A second, independent connection for the reference queries, opened straight through
// the bound API rather than through the engine.
static sqlite3 *refDB = NULL;

static std::vector<std::vector<std::string> > refQuery(const std::string &sql, int cols) {
    std::vector<std::vector<std::string> > out;
    sqlite3_stmt *st = NULL;
    const std::wstring w = widen(sql);
    if (SQ.prepare16_v2(refDB, w.c_str(), -1, &st, NULL)!=SQLITE_OK || st==NULL)
    {
        printf("    reference query failed: %s\n", sql.c_str());
        failures++;
        return out;
    }
    while (SQ.step(st)==SQLITE_ROW)
    {
        std::vector<std::string> row;
        for (int c = 0; c < cols; c++)
        {
            const wchar_t *t = (const wchar_t*)SQ.column_text16(st, c);
            std::string s;
            if (t) for (const wchar_t *p = t; *p; p++) s.push_back((char)(*p & 0xFF));
            row.push_back(s);
        }
        out.push_back(row);
    }
    SQ.finalize(st);
    return out;
}

// The fingerprints are raw BLOBs in imagesPixels since schema v3, so they come back
// byte for byte and need no wchar_t adapter at all - the shim only has to lie about the
// *16 text entry points.
static std::vector<unsigned char> refQueryBlob(const std::string &sql, bool &found) {
    std::vector<unsigned char> out;
    found = false;
    sqlite3_stmt *st = NULL;
    const std::wstring w = widen(sql);
    if (SQ.prepare16_v2(refDB, w.c_str(), -1, &st, NULL)!=SQLITE_OK || st==NULL)
       return out;

    if (SQ.step(st)==SQLITE_ROW)
    {
       const unsigned char *b = (const unsigned char*)SQ.column_blob(st, 0);
       const int n = SQ.column_bytes(st, 0);
       if (b!=NULL && n > 0)
       {
          out.assign(b, b + n);
          found = true;
       }
    }
    SQ.finalize(st);
    return out;
}

struct ColSet {
    const char *cols;
    int         prec;
    const char *notnull;
    int         wantHash;
    int         wantPix;
};

static const char *NOT_FLOATS[] = {"fcreated","fmodified","fsize","imgfile","dHash","wHash","d2Hash",
                                   "pHash","imgwidth","imgheight","imgframes","imgdpi","imgpixfmt", NULL};
static bool isNotFloat(const std::string &c) {
    for (int i = 0; NOT_FLOATS[i]; i++) if (c==NOT_FLOATS[i]) return true;
    return false;
}
static bool isNocase(const std::string &c) {
    return (c=="imgfile" || c=="imgpixfmt" || c=="imgfolder");
}

static std::vector<std::string> split(const std::string &s, char sep) {
    std::vector<std::string> out;
    size_t a = 0;
    for (;;) {
        const size_t b = s.find(sep, a);
        if (b==std::string::npos) { out.push_back(s.substr(a)); break; }
        out.push_back(s.substr(a, b - a));
        a = b + 1;
    }
    return out;
}

static std::string selExpr(const std::string &c, int prec) {
    if (isNotFloat(c)) return c;
    char buf[128];
    snprintf(buf, sizeof(buf), "Round(%s,%d)", c.c_str(), prec);
    return buf;
}

// The self-join retrieveDupesByProperties() used before the engine took over.
static std::string oldSQL(const std::vector<std::string> &cols, int prec, const char *notnull) {
    std::string selcols, grp, on;
    for (size_t i = 0; i < cols.size(); i++)
    {
        if (i) { selcols += ", "; grp += ", "; on += " AND "; }
        selcols += selExpr(cols[i], prec) + " AS " + cols[i];
        grp += selExpr(cols[i], prec);
        on += (isNotFloat(cols[i]) ? ("a." + cols[i]) : ("Round(a." + cols[i] + "," + std::to_string(prec) + ")"))
            + " = b." + cols[i];
    }
    return "SELECT a.imgidu, b.groupID FROM images AS a JOIN (SELECT " + selcols +
           ", ROWID AS groupID FROM images WHERE isDeleted=0 AND ifnull(" + notnull +
           ",'')!='' GROUP BY " + grp + " HAVING count(*)>1) AS b ON (" + on +
           ") WHERE a.isDeleted=0 AND ifnull(a." + std::string(notnull) + ",'')!=''";
}

// What AHK now builds for the engine: a plain ordered scan, columns in the fixed layout
// dupesQueryBegin() documents.
static std::string newSQL(const std::vector<std::string> &cols, int prec, const char *notnull,
                          bool wantHash, bool wantFlip, bool wantPix) {
    std::string s = "SELECT images.imgidu, fullPath, imgmegapix, fsize";
    if (wantHash) s += ", dHash";
    if (wantFlip) s += ", HdHash";
    if (wantPix)  s += ", p.big";
    std::string order;
    for (size_t i = 0; i < cols.size(); i++)
    {
        s += ", " + selExpr(cols[i], prec) + " AS k" + std::to_string(i);
        if (i) order += ", ";
        order += "k" + std::to_string(i);
    }
    s += " FROM images";
    if (wantPix) s += " LEFT JOIN imagesPixels AS p ON p.imgidu=images.imgidu";
    s += " WHERE images.isDeleted=0 AND ifnull(" + std::string(notnull) + ",'')!=''";
    if (wantFlip) s += " AND ifnull(dHash,'')!=''";
    s += " ORDER BY " + order + ", imgmegapix, fsize";
    return s;
}

typedef std::set<std::set<long long> > Partition;

static Partition partitionOf(const std::map<long long, std::vector<long long> > &byGroup) {
    Partition p;
    for (std::map<long long, std::vector<long long> >::const_iterator it = byGroup.begin(); it != byGroup.end(); ++it)
        if (it->second.size() > 1)
           p.insert(std::set<long long>(it->second.begin(), it->second.end()));
    return p;
}

static UINT nocaseMaskFor(const std::vector<std::string> &cols) {
    UINT m = 0;
    for (size_t i = 0; i < cols.size(); i++) if (isNocase(cols[i])) m |= (1u << i);
    return m;
}

// ---- the grouping equivalence --------------------------------------------------------

static void groupingMatchesSelfJoin(const char *dbPath) {
    static const ColSet sets[] = {
        {"imgwhratio,imgframes",                                            1, "dHash", 1, 1},
        {"imgwhratio,imgframes",                                            5, "dHash", 1, 0},
        {"fsize,imgmegapix,imgwhratio,imgframes",                           2, "dHash", 1, 1},
        {"kbfsize,imgframes,imgmegapix,imgwhratio,imgavg,imghpeak,imgmedian,imghlow", 2, "dHash", 0, 0},
        {"imgfile,imgframes",                                               1, "dHash", 0, 0},
        {"fsize,imgfile,imgframes",                                         1, "dHash", 1, 0},
        {"imgpixfmt,imgwidth,imgheight",                                    1, "dHash", 1, 1},
        {"imgmedian,imgavg,imghpeak",                                       3, "dHash", 0, 0},
        {"fcreated,fmodified",                                              1, "dHash", 0, 0},
        {"imgdpi,imgpixfmt",                                                1, "dHash", 1, 0},
        {"imgmegapix",                                                      0, "dHash", 1, 1},
        {"imgavg,imghrms,imghmode,imghminu,imghrange",                      2, "dHash", 0, 0},
    };
    const int n = (int)(sizeof(sets)/sizeof(sets[0]));

    int mismatches = 0, totalGroups = 0, totalRows = 0;
    for (int s = 0; s < n; s++)
    {
        const std::vector<std::string> cols = split(sets[s].cols, ',');

        std::map<long long, std::vector<long long> > refByGroup;
        const std::vector<std::vector<std::string> > ref = refQuery(oldSQL(cols, sets[s].prec, sets[s].notnull), 2);
        for (size_t i = 0; i < ref.size(); i++)
            refByGroup[atoll(ref[i][1].c_str())].push_back(atoll(ref[i][0].c_str()));

        const std::wstring sql = widen(newSQL(cols, sets[s].prec, sets[s].notnull,
                                              sets[s].wantHash!=0, false, sets[s].wantPix!=0));
        if (!dupesQueryBegin(sql.c_str(), (int)cols.size(), nocaseMaskFor(cols),
                             sets[s].wantHash, 0, sets[s].wantPix, 1024, 1, 0, 1))
        {
            printf("    dupesQueryBegin failed for %s\n", sets[s].cols);
            failures++;
            continue;
        }
        while (dupesQueryStep(/*msBudget*/ 1) > 0) {}

        std::map<long long, std::vector<long long> > gotByGroup;
        std::vector<DupeCandRow> rows(dupesQueryRowCount());
        if (!rows.empty())
           dupesFetchRows(rows.data(), 0, (UINT)rows.size());
        for (size_t i = 0; i < rows.size(); i++)
            gotByGroup[rows[i].groupID].push_back(rows[i].imgidu);

        totalRows += (int)rows.size();
        totalGroups += (int)gotByGroup.size();
        if (partitionOf(refByGroup)!=partitionOf(gotByGroup))
        {
            mismatches++;
            printf("    MISMATCH cols=%s prec=%d  selfjoin=%d groups, scan=%d groups\n",
                   sets[s].cols, sets[s].prec, (int)partitionOf(refByGroup).size(),
                   (int)partitionOf(gotByGroup).size());
        }
    }

    char msg[160];
    snprintf(msg, sizeof(msg), "%d column sets, %d candidates in %d groups: same as the self-join",
             n, totalRows, totalGroups);
    check(mismatches==0, msg);
    check(totalRows > 100 && totalGroups > 20, "the test database really does contain duplicates");
    (void)dbPath;
}

// ---- the rows AHK reads back ---------------------------------------------------------

static void rowsMatchTheDatabase() {
    const std::vector<std::string> cols = split("imgpixfmt,imgwidth,imgheight", ',');
    const std::wstring sql = widen(newSQL(cols, 1, "dHash", true, true, true));
    check(dupesQueryBegin(sql.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 1, 1, 1024, 1, 0, 1)==1,
          "dupesQueryBegin accepts the flipped-hash + fingerprint layout");
    while (dupesQueryStep(150) > 0) {}

    const UINT n = dupesQueryRowCount();
    std::vector<DupeCandRow> rows(n);
    if (n) dupesFetchRows(rows.data(), 0, n);
    const wchar_t *paths = (const wchar_t*)dupesGetPathBuffer();

    // every candidate's path, fsize and megapix must be what the database holds
    int bad = 0, checked = 0, withPix = 0;
    for (UINT i = 0; i < n; i += 7)
    {
        char q[256];
        snprintf(q, sizeof(q), "SELECT fullPath, fsize, imgmegapix, ifnull((SELECT length(big) FROM imagesPixels WHERE imgidu=images.imgidu),0) FROM images WHERE imgidu=%lld",
                 (long long)rows[i].imgidu);
        const std::vector<std::vector<std::string> > r = refQuery(q, 4);
        if (r.size()!=1) { bad++; continue; }

        std::string got;
        for (const wchar_t *p = paths + rows[i].pathOffset; *p; p++) got.push_back((char)(*p & 0xFF));
        if (got!=r[0][0]) bad++;
        else if (atoll(r[0][1].c_str())!=rows[i].fsize) bad++;
        else if (fabs(atof(r[0][2].c_str()) - rows[i].megapix) > 1e-9) bad++;
        if (atoi(r[0][3].c_str())==1024) withPix++;
        checked++;
    }
    check(checked > 10, "enough rows sampled to be meaningful");
    check(bad==0, "path, fsize and megapix match the database row for row");
    check(withPix > 0, "the sample includes rows that carry a fingerprint");

    // fingerprints have to land on the right row: read one straight from the database and
    // compare it with what the engine put in the sweep's byte array
    int pixBad = 0, pixChecked = 0, pixAbsent = 0;
    for (UINT i = 0; i < n && pixChecked < 25; i++)
    {
        char q[256];
        snprintf(q, sizeof(q), "SELECT big FROM imagesPixels WHERE imgidu=%lld", (long long)rows[i].imgidu);
        bool found = false;
        const std::vector<unsigned char> r = refQueryBlob(q, found);
        if (!found || r.size()!=1024)
        {
            if (dupesPixOK[i]!=0) pixBad++;   // no fingerprint stored -> must be flagged absent
            else pixAbsent++;
            continue;
        }
        if (dupesPixOK[i]!=1) { pixBad++; continue; }
        for (int k = 0; k < 1024; k++)
        {
            if (dupesPixData[(size_t)i * 1024 + k] != r[k]) { pixBad++; break; }
        }
        pixChecked++;
    }
    check(pixChecked > 5 && pixBad==0, "fingerprints decode to the stored bytes, on the right rows");
    check(pixAbsent > 0, "and a row with no fingerprint is flagged absent, not decoded as zeros");

    // the hashes: parsed straight out of the hex text
    int hashBad = 0, hashChecked = 0;
    for (UINT i = 0; i < n && hashChecked < 25; i += 3)
    {
        char q[256];
        snprintf(q, sizeof(q), "SELECT dHash, ifnull(HdHash,'') FROM images WHERE imgidu=%lld", (long long)rows[i].imgidu);
        const std::vector<std::vector<std::string> > r = refQuery(q, 2);
        if (r.size()!=1) continue;
        const UINT64 want = strtoull(r[0][0].c_str(), NULL, 16);
        if (dupesScanHashes[i]!=want) hashBad++;
        const UINT64 wantFlip = r[0][1].empty() ? want : strtoull(r[0][1].c_str(), NULL, 16);
        if (dupesScanFlipped[i]!=wantFlip) hashBad++;
        hashChecked++;
    }
    check(hashChecked > 5 && hashBad==0, "hashes parse to the stored value; a missing flip mirrors it");
}

// ---- the keep mask -------------------------------------------------------------------

static void keepMaskRecutsGroups() {
    const std::vector<std::string> cols = split("imgwhratio,imgframes", ',');
    const std::wstring sql = widen(newSQL(cols, 1, "dHash", true, false, true));
    dupesQueryBegin(sql.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 1, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}

    const UINT n = dupesQueryRowCount();
    std::vector<DupeCandRow> rows(n);
    dupesFetchRows(rows.data(), 0, n);

    // remember the fingerprint and hash of a row that will survive the mask, so the
    // compaction can be checked for having moved the right bytes
    std::vector<unsigned char> keep(n, 1);
    for (UINT i = 0; i < n; i += 3) keep[i] = 0;
    UINT witness = 0;
    for (UINT i = 0; i < n; i++) if (keep[i]) { witness = i; break; }
    const UINT64 witnessHash = dupesScanHashes[witness];
    std::vector<unsigned char> witnessPix(dupesPixData.begin() + (size_t)witness * 1024,
                                          dupesPixData.begin() + (size_t)(witness + 1) * 1024);
    const unsigned char witnessOK = dupesPixOK[witness];

    // what the groups should look like afterwards
    std::map<UINT, UINT> keptPerGroup;
    for (UINT i = 0; i < n; i++) if (keep[i]) keptPerGroup[rows[i].groupID]++;
    UINT wantGroups = 0, wantRows = 0;
    for (std::map<UINT, UINT>::const_iterator it = keptPerGroup.begin(); it != keptPerGroup.end(); ++it)
    { wantGroups++; wantRows += it->second; }

    const int built = dupesScanBuildFromQuery(keep.data(), n, /*idBase*/ 100);
    check(built==1, "dupesScanBuildFromQuery accepts a partial keep mask");
    check(dupesScanRows==wantRows, "the candidate set holds exactly the kept rows");
    check(dupesScanGroupStart.size()==(size_t)wantGroups + 1, "one boundary per surviving group, plus the close");
    check(dupesScanIDs.size()==wantRows && dupesScanIDs[0]==101,
          "row IDs continue from idBase, one per kept row");
    check(dupesScanHashes.size()==wantRows && dupesScanHashes[0]==witnessHash,
          "compaction moved the hashes, not just the count");
    check(dupesPixOK.size()==wantRows && dupesPixOK[0]==witnessOK &&
          memcmp(&dupesPixData[0], witnessPix.data(), 1024)==0,
          "compaction moved the fingerprints with them");

    // boundaries must be strictly ascending and end exactly on the row count
    bool ascending = true;
    for (size_t g = 1; g < dupesScanGroupStart.size(); g++)
        if (dupesScanGroupStart[g] <= dupesScanGroupStart[g - 1]) ascending = false;
    check(ascending, "group boundaries ascend");
    check(dupesScanGroupStart.back()==dupesScanRows, "the last boundary closes the candidate set");

    // and the sweep runs on it
    INT64 total = 0;
    for (size_t g = 0; g + 1 < dupesScanGroupStart.size(); g++)
    {
        const INT64 m = dupesScanGroupStart[g + 1] - dupesScanGroupStart[g];
        total += m * (m - 1) / 2;
    }
    check(dupesScanState.total==total, "the comparison total counts only the surviving groups");
    while (dupesScanStep(12, 0, 0, 0, 0, 50)) {}
    check(dupesScanState.phase==5 && dupesScanState.done==dupesScanState.total,
          "the sweep runs to completion on a masked candidate set");

    // a mask that keeps nothing must not leave a half-built candidate set behind
    dupesQueryBegin(sql.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 1, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    std::vector<unsigned char> none(dupesQueryRowCount(), 0);
    check(dupesScanBuildFromQuery(none.data(), (UINT)none.size(), 0)==0, "an empty keep mask builds nothing");
    check(dupesScanStep(12, 0, 0, 0, 0, 50)==0, "... and the sweep has nothing to do");
}

// ---- cancellation --------------------------------------------------------------------

static void cancelStopsTheQuery() {
    const std::vector<std::string> cols = split("imgwhratio,imgframes", ',');
    const std::wstring sql = widen(newSQL(cols, 1, "dHash", true, false, true));
    dupesQueryBegin(sql.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 1, 1024, 1, 0, 1);
    dupesEngineCancel();
    const int r = dupesQueryStep(150);
    check(r==-1, "a cancelled query reports failure rather than an empty result");
    check(dupesScanState.phase==-1, "... and the phase says so");
    wchar_t err[256];
    const int len = dupesEngineLastError(err, 256);
    check(len > 0, "... and leaves a message for the journal");
    if (getenv("QPV_TEST_VERBOSE")) { std::string s; for (int i = 0; i < len; i++) s.push_back((char)err[i]); printf("    [dbg] %s\n", s.c_str()); }

    // and the engine recovers: the next query runs normally
    dupesQueryBegin(sql.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 1, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    check(dupesQueryRowCount() > 0, "the engine recovers for the next scan");
}

static void rejectsBadInput() {
    const std::wstring bad = L"SELECT imgidu FROM images";
    check(dupesQueryBegin(bad.c_str(), 2, 0, 0, 0, 0, 0, 1, 0, 1)==0, "a SELECT with the wrong column count is rejected");
    const std::wstring nonsense = L"SELECT nope FROM nothing";
    check(dupesQueryBegin(nonsense.c_str(), 1, 0, 0, 0, 0, 0, 1, 0, 1)==0, "an unpreparable statement is rejected");
    check(dupesQueryStep(10)==-1, "... and stepping it reports an error");

    // 2 (dHash, 72), 3 (pHash, 1024), 4 (wHash, 1024) and 5 (d2Hash, 1024) are the hashes.
    // Anything outside 2..5 or with a mismatched fingerprint length must be refused.
    const std::wstring anySel = L"SELECT imgidu, 1 FROM images LIMIT ?1";
    const std::wstring anyUpd = L"UPDATE images SET wHash=?1 WHERE imgidu=?2";
    check(dupesHashBegin(refDB, anySel.c_str(), anyUpd.c_str(), 1, 72, 1, 1)==0 &&
          dupesHashBegin(refDB, anySel.c_str(), anyUpd.c_str(), 6, 1024, 1, 1)==0,
          "a hash kind outside 2..5 is refused");
    check(dupesHashBegin(refDB, anySel.c_str(), anyUpd.c_str(), 4, 72, 1, 1)==0 &&
          dupesHashBegin(refDB, anySel.c_str(), anyUpd.c_str(), 5, 72, 1, 1)==0 &&
          dupesHashBegin(refDB, anySel.c_str(), anyUpd.c_str(), 2, 1024, 1, 1)==0,
          "and so is a fingerprint length that does not belong to the kind");
}

// ---- hash generation, end to end -----------------------------------------------------
//
// dupesHashStep() reads fingerprints, hashes them and writes the hex back through a
// prepared statement, all on one connection. Two things have to hold that no amount of
// arithmetic testing can show: the values land on the right rows, and the loop terminates
// - a batch that moved nothing would otherwise re-read the same rows for ever.
//
// Every case below runs twice, because one qpvmain.dll has to serve two query shapes.
// generateSQLimageFingerPrintHash() sends the keyset cursor when the DLL beside it exports
// dupesHashHasKeyset(), and the plain "LIMIT ?1" when it does not; a build that only
// worked with the form it ships with would break the other pairing silently, and hashing
// nothing at all while reporting success is not a failure anybody would notice.
static std::wstring hashSelectSQL(const char *pixCol, const char *hashCol, bool keyset) {
    std::string s = std::string("SELECT images.imgidu, p.") + pixCol
                  + " FROM images LEFT JOIN imagesPixels AS p ON p.imgidu=images.imgidu"
                  + " WHERE +images.isDeleted=0 AND p." + pixCol + " IS NOT NULL"
                  + " AND " + hashCol + " IS NULL";
    if (keyset)
       s += " AND images.imgidu>?2 ORDER BY images.imgidu";

    return widen(s + " LIMIT ?1");
}

static void hashGenerationWritesBack(const char *dbPath, bool keyset) {
    // a scratch copy, so the shared test database keeps its NULL hashes for other runs
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "cp -f '%s' '%s.hash' 2>/dev/null", dbPath, dbPath);
    if (system(cmd)!=0) { printf("    could not copy the test database\n"); failures++; return; }

    std::string scratch = std::string(dbPath) + ".hash";
    sqlite3 *db = NULL;
    std::vector<char> u8(scratch.begin(), scratch.end());
    u8.push_back(0);
    if (SQ.open_v2(u8.data(), &db, SQLITE_OPEN_READWRITE, NULL)!=SQLITE_OK) {
        printf("    could not open the scratch database read-write\n"); failures++; return;
    }

    // clear wHash so there is work to do, and count what should be filled
    const std::wstring clr = widen("UPDATE images SET wHash=NULL");
    sqlite3_stmt *st = NULL;
    SQ.prepare16_v2(db, clr.c_str(), -1, &st, NULL);
    SQ.step(st); SQ.finalize(st);

    const std::wstring cnt = widen("SELECT count(*) FROM images LEFT JOIN imagesPixels AS p"
                                   " ON p.imgidu=images.imgidu WHERE images.isDeleted=0 "
                                   "AND p.big IS NOT NULL AND wHash IS NULL");
    long long want = 0;
    SQ.prepare16_v2(db, cnt.c_str(), -1, &st, NULL);
    if (SQ.step(st)==SQLITE_ROW) want = SQ.column_int64(st, 0);
    SQ.finalize(st);
    check(want > 100, "the scratch database has fingerprints waiting to be hashed");

    const std::wstring sel = hashSelectSQL("big", "wHash", keyset);
    const std::wstring upd = widen("UPDATE images SET wHash=?1 WHERE imgidu=?2");
    check(dupesHashBegin(db, sel.c_str(), upd.c_str(), /*wHash*/ 4, 1024, /*gray*/ 1, 1)==1,
          "dupesHashBegin prepares both statements");

    int steps = 0;
    while (dupesHashStep(64) > 0) {
        steps++;
        if (steps > 10000) { printf("    the hash loop did not terminate\n"); failures++; break; }
    }
    check(steps > 1, "the batch loop really does iterate");
    check(dupesHashWrittenCount()==want, "every waiting row was written exactly once");
    check(dupesHashFailedCount()==0, "no update failed");
    dupesHashEnd();

    // nothing left to do, and the values are right: recompute one by hand
    long long left = 0;
    SQ.prepare16_v2(db, cnt.c_str(), -1, &st, NULL);
    if (SQ.step(st)==SQLITE_ROW) left = SQ.column_int64(st, 0);
    SQ.finalize(st);
    check(left==0, "the SELECT is empty afterwards, which is what ends the loop");

    const std::wstring chk = widen("SELECT images.imgidu, p.big, wHash FROM images"
                                   " JOIN imagesPixels AS p ON p.imgidu=images.imgidu"
                                   " WHERE wHash IS NOT NULL AND length(p.big)=1024 LIMIT 40");
    int bad = 0, checked = 0;
    SQ.prepare16_v2(db, chk.c_str(), -1, &st, NULL);
    while (SQ.step(st)==SQLITE_ROW) {
        const unsigned char *pix = (const unsigned char*)SQ.column_blob(st, 1);
        const int n = SQ.column_bytes(st, 1);
        if (pix==NULL || n!=1024) continue;
        int decoded[1024];
        for (int i = 0; i < 1024; i++)
            decoded[i] = (int)pix[i];             // grayCompressor 1
        wchar_t expect[32];
        dupesHexHash(dupesWHash(decoded), expect, 32);
        const wchar_t *stored = (const wchar_t*)SQ.column_text16(st, 2);
        if (stored==NULL || wcscmp(stored, expect)!=0) bad++;
        checked++;
    }
    SQ.finalize(st);
    check(checked > 10 && bad==0, "the stored hex is this row's own wHash");

    // Also verify d2Hash (kind=5, 32x32 big) write-back end-to-end
    if (keyset)
    {
       const std::wstring d2clr = widen("UPDATE images SET d2Hash=NULL");
       SQ.prepare16_v2(db, d2clr.c_str(), -1, &st, NULL);
       SQ.step(st); SQ.finalize(st);
       const std::wstring d2sel = hashSelectSQL("big", "d2Hash", true);
       const std::wstring d2upd = widen("UPDATE images SET d2Hash=?1 WHERE imgidu=?2");
       check(dupesHashBegin(db, d2sel.c_str(), d2upd.c_str(), /*d2Hash*/ 5, 1024, /*gray*/ 3, 1)==1,
             "dupesHashBegin prepares d2Hash with compressor 3");
       int d2steps = 0;
       while (dupesHashStep(64) > 0 && ++d2steps < 10000) {}
       check(dupesHashWrittenCount()==want && dupesHashFailedCount()==0,
             "d2Hash writes every waiting row cleanly");
       dupesHashEnd();

       const std::wstring d2chk = widen("SELECT images.imgidu, p.big, d2Hash FROM images"
                                        " JOIN imagesPixels AS p ON p.imgidu=images.imgidu"
                                        " WHERE d2Hash IS NOT NULL AND length(p.big)=1024 LIMIT 40");
       int d2bad = 0, d2checked = 0;
       SQ.prepare16_v2(db, d2chk.c_str(), -1, &st, NULL);
       while (SQ.step(st)==SQLITE_ROW) {
           const unsigned char *pix = (const unsigned char*)SQ.column_blob(st, 1);
           const int n = SQ.column_bytes(st, 1);
           if (pix==NULL || n!=1024) continue;
           int decoded[1024];
           for (int i = 0; i < 1024; i++)
               decoded[i] = dupesDiscretize((int)pix[i], 3);
           wchar_t expect[32];
           dupesHexHash(dupesDHash2D(decoded), expect, 32);
           const wchar_t *stored = (const wchar_t*)SQ.column_text16(st, 2);
           if (stored==NULL || wcscmp(stored, expect)!=0) d2bad++;
           d2checked++;
       }
       SQ.finalize(st);
       check(d2checked > 10 && d2bad==0, "stored d2Hash matches dupesDHash2D() at compressor 3");
    }

    // O2: exercise compact uint8_t pHash path (dupesHashByteBuf + QPV_SQLITE_STATIC) at compressor 2
    if (keyset)
    {
       const std::wstring pclr = widen("UPDATE images SET pHash=NULL");
       SQ.prepare16_v2(db, pclr.c_str(), -1, &st, NULL);
       SQ.step(st); SQ.finalize(st);
       const std::wstring psel = hashSelectSQL("big", "pHash", true);
       const std::wstring pupd = widen("UPDATE images SET pHash=?1 WHERE imgidu=?2");
       check(dupesHashBegin(db, psel.c_str(), pupd.c_str(), /*pHash*/ 3, 1024, /*gray*/ 2, 1)==1,
             "O2: dupesHashBegin prepares pHash with compressor 2");
       int psteps = 0;
       while (dupesHashStep(64) > 0 && ++psteps < 10000) {}
       check(dupesHashWrittenCount() > 100 && dupesHashFailedCount()==0,
             "O2: pHash byte-buffer loop writes all rows cleanly");
       dupesHashEnd();

       const std::wstring pchk = widen("SELECT images.imgidu, p.big, pHash FROM images"
                                       " JOIN imagesPixels AS p ON p.imgidu=images.imgidu"
                                       " WHERE pHash IS NOT NULL AND length(p.big)=1024 LIMIT 40");
       int pbad = 0, pchecked = 0;
       SQ.prepare16_v2(db, pchk.c_str(), -1, &st, NULL);
       while (SQ.step(st)==SQLITE_ROW) {
           const unsigned char *pix = (const unsigned char*)SQ.column_blob(st, 1);
           const int n = SQ.column_bytes(st, 1);
           if (pix==NULL || n!=1024) continue;
           int decoded[1024];
           for (int i = 0; i < 1024; i++)
               decoded[i] = dupesDiscretize((int)pix[i], 2);
           wchar_t expect[32];
           dupesHexHash(dupesPHash(decoded, 1), expect, 32);
           const wchar_t *stored = (const wchar_t*)SQ.column_text16(st, 2);
           if (stored==NULL || wcscmp(stored, expect)!=0) pbad++;
           pchecked++;
       }
       SQ.finalize(st);
       check(pchecked > 10 && pbad==0, "O2: stored pHash matches dupesPHash() at compressor 2");
    }

    SQ.close_v2(db);
    snprintf(cmd, sizeof(cmd), "rm -f '%s'", scratch.c_str());
    if (system(cmd)) {}
}

// ---- hash generation over fingerprints that cannot be hashed -------------------------
//
// A fingerprint of the wrong length has no hash, so the row has to be taken out of the
// "hash IS NULL" result set some other way or the loop re-reads it forever. Three things
// about how that is done are load-bearing and none of them is obvious:
//
//   - the marker is the EMPTY string, never "0". "0" is a real hash value - a uniform
//     image hashes to zero - and the candidate query keeps every row for which
//     ifnull(hash,'')!='', so "0" would collect all of these into one phantom duplicate
//     group together with every flat image in the library.
//   - a batch that is entirely unhashable must NOT report the run as finished. The SELECT
//     is capped at the batch size, so such a batch says nothing about the rows behind it.
//   - they are not write failures, and are counted apart from them.
static long long qeScalar(sqlite3 *db, const char *sql) {
    const std::wstring w = widen(sql);
    sqlite3_stmt *st = NULL;
    long long v = -1;
    if (SQ.prepare16_v2(db, w.c_str(), -1, &st, NULL)!=SQLITE_OK || st==NULL)
       return -1;

    if (SQ.step(st)==SQLITE_ROW)
       v = SQ.column_int64(st, 0);

    SQ.finalize(st);
    return v;
}

static void qeExec(sqlite3 *db, const char *sql) {
    const std::wstring w = widen(sql);
    sqlite3_stmt *st = NULL;
    if (SQ.prepare16_v2(db, w.c_str(), -1, &st, NULL)!=SQLITE_OK || st==NULL)
       return;

    SQ.step(st);
    SQ.finalize(st);
}

static void hashGenerationSkipsShortFingerprints(const char *dbPath, bool keyset) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "cp -f '%s' '%s.short' 2>/dev/null", dbPath, dbPath);
    if (system(cmd)!=0) { printf("    could not copy the test database\n"); failures++; return; }

    std::string scratch = std::string(dbPath) + ".short";
    sqlite3 *db = NULL;
    std::vector<char> u8(scratch.begin(), scratch.end());
    u8.push_back(0);
    if (SQ.open_v2(u8.data(), &db, SQLITE_OPEN_READWRITE, NULL)!=SQLITE_OK) {
        printf("    could not open the scratch database read-write\n"); failures++; return;
    }

    // Truncate the fingerprints of the 80 lowest identities by one byte. The batch below
    // is 64, so the first batch lands wholly inside the damaged run - which is exactly the
    // case that used to end the whole loop. The keyset form reads in imgidu order and hits
    // it by construction; the plain LIMIT scans, and lands there because those rows are
    // physically first as well.
    qeExec(db, "UPDATE images SET wHash=NULL");
    qeExec(db, "UPDATE imagesPixels SET big=substr(big, 1, 1023) WHERE imgidu IN"
               " (SELECT imgidu FROM images WHERE isDeleted=0 ORDER BY imgidu LIMIT 80)");

    const char *scopeSQL = " FROM images LEFT JOIN imagesPixels AS p ON p.imgidu=images.imgidu"
                           " WHERE images.isDeleted=0 AND p.big IS NOT NULL";
    const long long shortRows = qeScalar(db, (std::string("SELECT count(*)") + scopeSQL + " AND length(p.big)!=1024").c_str());
    const long long goodRows  = qeScalar(db, (std::string("SELECT count(*)") + scopeSQL + " AND length(p.big)=1024").c_str());
    check(shortRows >= 64, "the scratch database has more short fingerprints than one batch holds");
    check(goodRows > 100,  "and good ones behind them");

    const std::wstring sel = hashSelectSQL("big", "wHash", keyset);
    const std::wstring upd = widen("UPDATE images SET wHash=?1 WHERE imgidu=?2");
    check(dupesHashBegin(db, sel.c_str(), upd.c_str(), 4, 1024, 1, 1)==1,
          "dupesHashBegin prepares both statements");

    int steps = 0;
    while (dupesHashStep(64) > 0) {
        steps++;
        if (steps > 10000) { printf("    the hash loop did not terminate\n"); failures++; break; }
    }

    check(dupesHashWrittenCount()==goodRows, "every hashable row was hashed, not just the ones before the damage");
    check(dupesHashSkippedCount()==shortRows, "and every unhashable one was counted as skipped");
    check(dupesHashFailedCount()==0, "a skipped fingerprint is not a failed write");
    dupesHashEnd();

    check(qeScalar(db, (std::string("SELECT count(*)") + scopeSQL + " AND wHash IS NULL").c_str())==0,
          "the SELECT is empty afterwards, which is what ends the loop");
    check(qeScalar(db, "SELECT count(*) FROM images WHERE wHash=''")==shortRows,
          "the short rows carry an empty hash");
    check(qeScalar(db, "SELECT count(*) FROM images WHERE wHash='0' AND imgidu IN"
                       " (SELECT imgidu FROM imagesPixels WHERE length(big)!=1024)")==0,
          "... and never the string \"0\", which is a legitimate hash value");
    check(qeScalar(db, "SELECT count(*) FROM images WHERE ifnull(wHash,'')!='' AND imgidu IN"
                       " (SELECT imgidu FROM imagesPixels WHERE length(big)!=1024)")==0,
          "so the candidate query's ifnull() guard drops them");

    SQ.close_v2(db);
    snprintf(cmd, sizeof(cmd), "rm -f '%s'", scratch.c_str());
    if (system(cmd)) {}
}

// ---- a database that refuses every write ----------------------------------------------
//
// The loop ends because rows stop matching the SELECT, and only a successful write makes
// that happen. A database that refuses the UPDATEs - out of space, opened read-only, a
// lock held by another connection - is therefore the one shape where the run has to be
// bounded by something else, and it is not a shape anybody reaches by hand.
//
// The keyset cursor is what bounds it: a row that could not be written is behind the
// cursor and is never offered again, so the run walks to the end of the library, reports
// every row as a failed write and stops. That is also the ONLY observable difference
// between a cursor that advances and one that stands still - on a healthy run the two
// produce identical output at very different cost - so this is the case that pins it.
// The plain LIMIT has no cursor to bound it and is stopped by the backstop in
// dupesHashStillMoving() instead, which answers -1 rather than re-reading for ever.
//
// A trigger stands in for the failure: RAISE(ABORT) makes every UPDATE against images
// come back SQLITE_CONSTRAINT, and nothing else about the database changes.
static void hashGenerationEndsWhenWritesFail(const char *dbPath, bool keyset) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "cp -f '%s' '%s.nowrite' 2>/dev/null", dbPath, dbPath);
    if (system(cmd)!=0) { printf("    could not copy the test database\n"); failures++; return; }

    std::string scratch = std::string(dbPath) + ".nowrite";
    sqlite3 *db = NULL;
    std::vector<char> u8(scratch.begin(), scratch.end());
    u8.push_back(0);
    if (SQ.open_v2(u8.data(), &db, SQLITE_OPEN_READWRITE, NULL)!=SQLITE_OK) {
        printf("    could not open the scratch database read-write\n"); failures++; return;
    }

    qeExec(db, "UPDATE images SET wHash=NULL");
    const long long want = qeScalar(db, "SELECT count(*) FROM images LEFT JOIN imagesPixels AS p"
                                        " ON p.imgidu=images.imgidu WHERE images.isDeleted=0"
                                        " AND p.big IS NOT NULL AND wHash IS NULL");
    // more rows than the backstop can reach in the batches it allows, or "it stopped early"
    // and "it walked the library" would be the same number
    check(want > 4*64, "there is more waiting to be hashed than a stalled loop could reach");
    qeExec(db, "CREATE TRIGGER qpvNoWrites BEFORE UPDATE ON images"
               " BEGIN SELECT RAISE(ABORT, 'the database is refusing writes'); END");

    const std::wstring sel = hashSelectSQL("big", "wHash", keyset);
    const std::wstring upd = widen("UPDATE images SET wHash=?1 WHERE imgidu=?2");
    check(dupesHashBegin(db, sel.c_str(), upd.c_str(), 4, 1024, 1, 1)==1,
          "dupesHashBegin prepares both statements");

    // generous and still nothing like unbounded: offering every row once is 1200/64 = 19
    // batches, and the backstop gives up after 3 that moved nothing
    const int cap = 200;
    int steps = 0, answer = 1;
    while ((answer = dupesHashStep(64)) > 0)
    {
        steps++;
        if (steps > cap)
           break;
    }

    check(steps <= cap, "the run ends by itself rather than re-reading rows it cannot write");
    check(dupesHashWrittenCount()==0, "and nothing was written, because nothing could be");
    if (keyset)
    {
       check(answer==0, "the keyset run reaches the end of the library and says so");
       check(dupesHashFailedCount()==want, "having offered every row exactly once, though none of them took");
    } else
    {
       wchar_t err[512];
       check(answer==-1, "the plain LIMIT is stopped by the backstop instead, as an error");
       check(dupesEngineLastError(err, 511) > 0, "... with something for the journal to say");
       check(dupesHashFailedCount() < want, "long before the library has been walked");
    }

    dupesHashEnd();
    SQ.close_v2(db);
    snprintf(cmd, sizeof(cmd), "rm -f '%s'", scratch.c_str());
    if (system(cmd)) {}
}

static void pairsCacheSurvivesFailedSearch() {
    const std::vector<std::string> cols = split("imgwhratio,imgframes", ',');
    const std::wstring sqlMSD = widen(newSQL(cols, 1, "dHash", true, false, true));
    const std::wstring sqlNoMSD = widen(newSQL(cols, 1, "dHash", true, false, false));

    dupesClearPairs();
    dupesQueryBegin(sqlMSD.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 1, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    check(dupesScanBuildFromQuery(NULL, 0, 0)==1, "initial MSD search builds candidates");
    while (dupesScanStep(12, 0, 0, 0, 0, 50)) {}
    dupesScanEnd();
    const UINT initialRows = dupesApplyFilter(0, 12, 0, 400, 0, 0, NULL, 0);
    const UINT basePairs = dupesPairCount();
    const int baseMSD = dupesHaveMSD();
    const std::vector<DupePairRec> baseList = dupesPairsList;
    check(initialRows >= 2 && basePairs > 0 && baseMSD==1, "initial search leaves a live MSD pair cache");

    // 1. Bad SQL in dupesQueryBegin() keeps existing pairs intact.
    check(dupesQueryBegin(L"SELECT nope FROM nothing", 1, 0, 0, 0, 0, 0, 1, 0, 1)==0, "bad SQL is rejected");
    check(dupesPairCount()==basePairs && dupesHaveMSD()==baseMSD, "bad query preserves cached pairs and MSD flag");

    // 2. Cancelled dupesQueryStep() keeps existing pairs intact.
    dupesQueryBegin(sqlNoMSD.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 0, 1024, 1, 0, 1);
    dupesEngineCancel();
    check(dupesQueryStep(150)==-1, "cancelled query fails");
    check(dupesPairCount()==basePairs && dupesHaveMSD()==baseMSD, "cancelled query preserves cached pairs");

    // 3. Empty keep mask (dupesScanBuildFromQuery returns 0) keeps existing pairs intact.
    dupesQueryBegin(sqlNoMSD.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 0, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    std::vector<unsigned char> none(dupesQueryRowCount(), 0);
    check(dupesScanBuildFromQuery(none.data(), (UINT)none.size(), 0)==0, "empty keep mask refuses build");
    dupesScanEnd();
    check(dupesPairCount()==basePairs && dupesHaveMSD()==baseMSD, "empty keep mask + dupesScanEnd preserves cached pairs");

    // 4. Sweep that finds 0 pairs restores the previous cache on dupesScanEnd().
    dupesQueryBegin(sqlNoMSD.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 0, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    check(dupesScanBuildFromQuery(NULL, 0, 0)==1, "zero-match sweep builds candidates");
    while (dupesScanStep(0, 0, 0, 0, 0, 50)) {}
    check(dupesScanState.pairs==0, "threshold 0 sweep finds zero pairs");
    dupesScanEnd();
    check(dupesPairCount()==basePairs && dupesHaveMSD()==baseMSD && !dupesHasSavedPairs,
          "zero-match sweep restores cached pairs on dupesScanEnd");

    // 5. Mid-sweep abort (phase != 5 at dupesScanEnd) restores the previous cache.
    dupesQueryBegin(sqlNoMSD.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 0, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    check(dupesScanBuildFromQuery(NULL, 0, 0)==1, "aborted sweep builds candidates");
    dupesScanState.phase = 3;
    dupesScanEnd();
    check(dupesPairCount()==basePairs && dupesHaveMSD()==baseMSD && !dupesHasSavedPairs,
          "aborted sweep restores cached pairs on dupesScanEnd");

    // 6. Sweep with pairs that all fail dupesApplyFilter() restores the previous cache.
    dupesQueryBegin(sqlNoMSD.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 0, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    check(dupesScanBuildFromQuery(NULL, 0, 0)==1, "post-sweep empty-filter search builds candidates");
    while (dupesScanStep(12, 0, 0, 0, 0, 50)) {}
    dupesScanEnd();
    check(dupesApplyFilter(64, 64, 0, 400, 0, 0, NULL, 0)==0, "impossible filter drops all rows");
    check(dupesPairCount()==basePairs && dupesHaveMSD()==baseMSD && !dupesHasSavedPairs &&
          memcmp(dupesPairsList.data(), baseList.data(), baseList.size() * sizeof(DupePairRec))==0,
          "failed dupesApplyFilter restores cached pairs byte for byte");

    // 7. Ctrl+F re-filter with 0 matches (no saved backup) keeps the live cache intact.
    check(dupesApplyFilter(64, 64, 0, 400, 0, 0, NULL, 0)==0, "impossible Ctrl+F filter drops all rows");
    check(dupesPairCount()==basePairs && dupesHaveMSD()==baseMSD, "failed Ctrl+F filter keeps live cache");

    // 8. A successful second search commits the new pairs and drops the saved backup.
    dupesQueryBegin(sqlNoMSD.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 0, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    check(dupesScanBuildFromQuery(NULL, 0, 0)==1, "second search builds candidates");
    while (dupesScanStep(12, 0, 0, 0, 0, 50)) {}
    dupesScanEnd();
    check(dupesApplyFilter(0, 12, 0, 400, 0, 0, NULL, 0) >= 2, "second search succeeds");
    check(dupesHaveMSD()==0 && !dupesHasSavedPairs && dupesSavedPairs.empty(),
          "successful second search commits new MSD flag and drops backup");

    // 9. Aborted first search with no prior cache clears partial pairs on dupesScanEnd().
    dupesClearPairs();
    dupesQueryBegin(sqlNoMSD.c_str(), (int)cols.size(), nocaseMaskFor(cols), 1, 0, 0, 1024, 1, 0, 1);
    while (dupesQueryStep(150) > 0) {}
    check(dupesScanBuildFromQuery(NULL, 0, 0)==1, "fresh aborted search builds candidates");
    dupesPairsList.push_back({1, 2, 0, QPV_MSD_NONE});
    dupesScanState.phase = 3;
    dupesScanEnd();
    check(dupesPairCount()==0 && dupesHaveMSD()==0, "aborted fresh sweep discards partial pairs");

    dupesClearPairs();
}

static std::string qeHex(const std::vector<unsigned char> &b) {
    static const char *digits = "0123456789abcdef";
    std::string s;
    for (size_t i = 0; i < b.size(); i++)
    {
        s += digits[b[i] >> 4];
        s += digits[b[i] & 15];
    }
    return s;
}

// The inverted check compares each image with the hash of its colour negative. Images and
// their exact negatives (fingerprint 255 - v), hashed by dupesHashStep() as a library is,
// must meet at distance 0 for every hash at compressor levels 1 and 4. The flat bands make
// ties, where the complement of a hash is not the negative's hash; the near-white band of
// the 32x32 fingerprint is what a discretised 256 has to stay white in.
static void negativesMeetTheirOriginals(const char *dbPath) {
    const std::string scratch = std::string(dbPath) + ".neg";
    remove(scratch.c_str());
    sqlite3 *db = NULL;
    if (SQ.open_v2(scratch.c_str(), &db, SQLITE_OPEN_READWRITE | 0x00000004 /*CREATE*/, NULL)!=SQLITE_OK || db==NULL)
    {
        printf("    could not create the negatives scratch database\n");
        failures++;
        return;
    }

    const int pairs = 12;
    std::string setup =
        "CREATE TABLE images (imgidu INTEGER PRIMARY KEY, fullPath TEXT, imgmegapix REAL, fsize INT,"
        " isDeleted INT, dHash TEXT, pHash TEXT, wHash TEXT, d2Hash TEXT, grp INT);"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY, small BLOB, big BLOB);";
    for (int k = 0; k < pairs; k++)
    {
        std::vector<unsigned char> small(72), big(1024);
        for (int i = 0; i < 72; i++)
        {
            const int x = i % 9, y = i / 9;
            small[i] = (unsigned char)((x < 5) ? 30 + 19 * x + 11 * y + 5 * k : 190 + 4 * k);
        }
        for (int i = 0; i < 1024; i++)
        {
            const int x = i % 32, y = i / 32;
            big[i] = (unsigned char)((x < 20) ? (int)(127.5 + 100.0 * sin(0.23 * x + 0.17 * y + k)) : 251 + k % 5);
        }
        for (int neg = 0; neg <= 1; neg++)
        {
            if (neg)
            {
               for (size_t i = 0; i < small.size(); i++) small[i] = (unsigned char)(255 - small[i]);
               for (size_t i = 0; i < big.size(); i++) big[i] = (unsigned char)(255 - big[i]);
            }
            const int id = 2 * k + 1 + neg;
            char row[160];
            snprintf(row, sizeof(row), "INSERT INTO images VALUES (%d, 'n%d.png', 1.0, %d, 0, NULL, NULL, NULL, NULL, 1);", id, id, 1000 + id);
            setup += row;
            setup += "INSERT INTO imagesPixels VALUES (" + std::to_string(id) + ", X'" + qeHex(small) + "', X'" + qeHex(big) + "');";
        }
    }
    check(SQ.exec!=NULL && SQ.exec(db, setup.c_str(), NULL, NULL, NULL)==SQLITE_OK, "negatives: populate scratch database");
    const std::wstring wScratch = widen(scratch);
    check(dupesEngineInit(wScratch.c_str())==1, "negatives: open scratch database");

    const int   kinds[4] = {2, 3, 4, 5};
    const char *cols[4]  = {"dHash", "pHash", "wHash", "d2Hash"};
    const char *pixs[4]  = {"small", "big", "big", "big"};
    int runs = 0, partnered = 0, met = 0, compacted = 0, complementMisses = 0, layoutGuarded = 0;
    for (int t = 0; t < 4; t++)
    {
        for (int level = 1; level <= 4; level += 3)
        {
            runs++;
            qeExec(db, (std::string("UPDATE images SET ") + cols[t] + "=NULL").c_str());
            const std::wstring sel = hashSelectSQL(pixs[t], cols[t], true);
            const std::wstring upd = widen(std::string("UPDATE images SET ") + cols[t] + "=?1 WHERE imgidu=?2");
            if (dupesHashBegin(db, sel.c_str(), upd.c_str(), kinds[t], (kinds[t]==2) ? 72 : 1024, level, 1)==1)
            {
               while (dupesHashStep(64) > 0) {}
            }
            dupesHashEnd();

            const std::wstring q = widen(std::string("SELECT images.imgidu, fullPath, imgmegapix, fsize, ") + cols[t]
                                 + ", p." + pixs[t] + ", grp AS k0 FROM images LEFT JOIN imagesPixels AS p"
                                 + " ON p.imgidu=images.imgidu ORDER BY k0, imgmegapix, fsize");
            if (dupesQueryBegin(q.c_str(), 1, 0, 1, 0, 0, 0, level, 0, 1)==0)
               layoutGuarded++;

            // ordered by fsize, so rows 2k and 2k+1 are an image and its negative
            dupesClearPairs();
            bool ok = dupesQueryBegin(q.c_str(), 1, 0, 1, 0, 0, 0, level, kinds[t], 1)==1;
            while (ok && dupesQueryStep(100) > 0) {}
            const UINT rows = dupesQueryRowCount();
            ok = ok && rows==(UINT)(2 * pairs) && dupesScanInverted.size()==rows && dupesScanHashes.size()==rows;
            bool partners = ok;
            for (UINT r = 0; ok && r + 1 < rows; r += 2)
            {
                if (dupesScanInverted[r]!=dupesScanHashes[r + 1] || dupesScanInverted[r + 1]!=dupesScanHashes[r])
                   partners = false;
                if (dupesScanHashes[r]==dupesScanHashes[r + 1])
                   partners = false;
                if (~dupesScanHashes[r]!=dupesScanHashes[r + 1])
                   complementMisses++;
            }
            if (partners)
               partnered++;

            if (ok && dupesScanBuildFromQuery(NULL, 0, 0)!=0)
            {
               while (dupesScanStep(1, 0, 0, 1, 0, 100) > 0) {}
               std::set<std::pair<UINT, UINT> > found;
               for (size_t i = 0; i < dupesPairsList.size(); i++)
                   if (dupesPairsList[i].hamDist==0)
                      found.insert(std::make_pair(std::min(dupesPairsList[i].idA, dupesPairsList[i].idB),
                                                  std::max(dupesPairsList[i].idA, dupesPairsList[i].idB)));
               int meetings = 0;
               for (UINT r = 0; r + 1 < rows; r += 2)
                   if (found.count(std::make_pair(r + 1, r + 2)))
                      meetings++;
               if (meetings==pairs)
                  met++;
            }

            // a keep mask drops rows 0 and 5: the negatives' hashes must close up with them
            dupesClearPairs();
            ok = dupesQueryBegin(q.c_str(), 1, 0, 1, 0, 0, 0, level, kinds[t], 1)==1;
            while (ok && dupesQueryStep(100) > 0) {}
            const std::vector<UINT64> before = dupesScanInverted;
            std::vector<unsigned char> keep(dupesQueryRowCount(), 1);
            if (ok && keep.size()==(size_t)(2 * pairs))
            {
               keep[0] = 0;
               keep[5] = 0;
               std::vector<UINT64> want;
               for (size_t i = 0; i < keep.size(); i++)
                   if (keep[i])
                      want.push_back(before[i]);
               if (dupesScanBuildFromQuery(keep.data(), (UINT)keep.size(), 0)!=0 && dupesScanInverted==want)
                  compacted++;
            }
            dupesClearPairs();
        }
    }
    check(layoutGuarded==runs, "negatives: an undeclared fingerprint column is rejected");
    check(partnered==runs, "negatives: each image's negative hash is its partner's hash");
    check(met==runs, "negatives: the sweep pairs every image with its negative at 0");
    check(complementMisses > 0, "... where the complement of a hash misses some of them");
    check(compacted==runs, "negatives: a keep mask closes their hashes up with the rows");

    // every option on, as the panel can send it: hash, flipped hash, the MSD fingerprint
    // and the negatives' one, which for pHash is p.big a second time
    {
        qeExec(db, "UPDATE images SET pHash=NULL");
        const std::wstring sel = hashSelectSQL("big", "pHash", true);
        const std::wstring upd = widen("UPDATE images SET pHash=?1 WHERE imgidu=?2");
        if (dupesHashBegin(db, sel.c_str(), upd.c_str(), 3, 1024, 1, 1)==1)
        {
           while (dupesHashStep(64) > 0) {}
        }
        dupesHashEnd();

        const std::wstring full = widen("SELECT images.imgidu, fullPath, imgmegapix, fsize, pHash, pHash, p.big,"
                                        " grp AS k0 FROM images LEFT JOIN imagesPixels AS p ON p.imgidu=images.imgidu"
                                        " ORDER BY k0, imgmegapix, fsize");
        dupesClearPairs();
        bool ok = dupesQueryBegin(full.c_str(), 1, 0, 1, 1, 1, 1024, 1, 3, 1)==1;
        while (ok && dupesQueryStep(100) > 0) {}
        const UINT rows = dupesQueryRowCount();
        ok = ok && rows==(UINT)(2 * pairs) && dupesScanInverted.size()==rows && dupesScanFlipped==dupesScanHashes
                && dupesPixOK.size()==rows && std::count(dupesPixOK.begin(), dupesPixOK.end(), 1)==(long)rows;
        for (UINT r = 0; ok && r + 1 < rows; r += 2)
            if (dupesScanInverted[r]!=dupesScanHashes[r + 1] || dupesScanInverted[r + 1]!=dupesScanHashes[r])
               ok = false;

        int meetings = 0;
        if (ok && dupesScanBuildFromQuery(NULL, 0, 0)!=0)
        {
           while (dupesScanStep(1, 0, 0, 1, 1, 100) > 0) {}
           for (size_t i = 0; i < dupesPairsList.size(); i++)
           {
               const DupePairRec &p = dupesPairsList[i];
               const UINT lo = std::min(p.idA, p.idB), hi = std::max(p.idA, p.idB);
               if (hi==lo + 1 && (lo % 2)==1 && p.hamDist==0 && p.mse==0)
                  meetings++;
           }
        }
        check(ok && meetings==pairs, "negatives: with flipped hashes and MSD too, they meet at 0, MSD 0");
        dupesClearPairs();
    }

    dupesEngineRelease();
    SQ.close_v2(db);
    remove(scratch.c_str());

    const std::wstring wmain = widen(dbPath);
    dupesEngineInit(wmain.c_str());
}

static int __cdecl qeInterruptNow(void*) { return 1; }

// Regression tests for S1, S3, S5, S6, S7, S9, S12.
static void auditRegressions(const char *dbPath) {
    // S1 + S6 + S7: run against a small dedicated scratch database
    const std::string scratch = std::string(dbPath) + ".audit";
    remove(scratch.c_str());
    sqlite3 *db = NULL;
    if (SQ.open_v2(scratch.c_str(), &db, SQLITE_OPEN_READWRITE | 0x00000004 /*CREATE*/, NULL)!=SQLITE_OK || db==NULL)
    {
        printf("    could not create audit scratch database\n");
        failures++;
        return;
    }

    const char *setupSQL =
        "CREATE TABLE images (imgidu INTEGER PRIMARY KEY, fullPath TEXT, imgmegapix REAL, fsize INT,"
        " dHash TEXT, grp INT, bigkey INTEGER, txt TEXT);"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY, small BLOB);"
        // Group 1: two valid dupes separated by an unparseable hash
        "INSERT INTO images VALUES (1, 'a.jpg', 1.0, 100, 'abcdef01', 1, 9223372036854775807, 'ABC');"
        "INSERT INTO images VALUES (2, 'bad.jpg', 1.0, 200, 'not_hex!', 1, 9223372036854775806, 'abc');"
        "INSERT INTO images VALUES (3, 'c.jpg', 1.0, 300, 'abcdef01', 1, 9223372036854775807, 'ABC');"
        // Group 2: four valid dupes separated by an overlong (>16 char) hash
        "INSERT INTO images VALUES (10, 'd1.jpg', 1.0, 100, '1234', 2, -9223372036854775808, 'XYZ');"
        "INSERT INTO images VALUES (11, 'd2.jpg', 1.0, 110, '1234', 2, -9223372036854775808, 'XYZ');"
        "INSERT INTO images VALUES (12, 'bad2.jpg', 1.0, 120, '0123456789abcdef0', 2, 0, 'xyz');"
        "INSERT INTO images VALUES (13, 'd3.jpg', 1.0, 130, '1234', 2, 18014398509481984, 'QWE');"
        "INSERT INTO images VALUES (14, 'd4.jpg', 1.0, 140, '1234', 2, 18014398509481984, 'qwe');"
        // Group 3: bad hash between distinct groups must not merge them
        "INSERT INTO images VALUES (20, 'e1.jpg', 1.0, 100, 'aaaa', 3, 1, 'k');"
        "INSERT INTO images VALUES (21, 'e2.jpg', 1.0, 110, 'aaaa', 3, 1, 'k');"
        "INSERT INTO images VALUES (22, 'bad3.jpg', 1.0, 120, 'zzz', 4, 2, 'k');"
        "INSERT INTO images VALUES (23, 'f1.jpg', 1.0, 100, 'bbbb', 5, 3, 'k');"
        "INSERT INTO images VALUES (24, 'f2.jpg', 1.0, 110, 'bbbb', 5, 3, 'k');"
        "INSERT INTO imagesPixels VALUES (1, zeroblob(72)), (2, zeroblob(72)), (3, zeroblob(72));";
    check(SQ.exec!=NULL && SQ.exec(db, setupSQL, NULL, NULL, NULL)==SQLITE_OK,
          "audit: populate scratch database");

    const std::wstring wScratch = widen(scratch);
    check(dupesEngineInit(wScratch.c_str())==1, "audit: open scratch database");

    // S1: unparseable hashes must not drop or split valid groups
    {
        const std::wstring sql =
            L"SELECT imgidu, fullPath, imgmegapix, fsize, dHash, grp AS k0"
            L" FROM images ORDER BY k0, imgmegapix, fsize";
        check(dupesQueryBegin(sql.c_str(), 1, 0, 1, 0, 0, 0, 1, 0, 1)==1, "S1: query begins");
        while (dupesQueryStep(100) > 0) {}
        check(dupesQueryRowCount()==10 && dupesQueryGroupCount()==4,
              "S1: bad hashes inside runs keep 2-row and 4-row groups intact (10 rows, 4 groups)");

        // Verify the 4-row group (grp=2) was not split and groups 3 and 5 stayed separate
        std::vector<DupeCandRow> rows(dupesQueryRowCount());
        dupesFetchRows(rows.data(), 0, (UINT)rows.size());
        bool okS1 = (rows.size()==10
                  && rows[0].imgidu==1 && rows[1].imgidu==3 && rows[0].groupID==rows[1].groupID
                  && rows[2].imgidu==10 && rows[5].imgidu==14 && rows[2].groupID==rows[5].groupID
                  && rows[6].imgidu==20 && rows[7].imgidu==21 && rows[6].groupID==rows[7].groupID
                  && rows[8].imgidu==23 && rows[9].imgidu==24 && rows[8].groupID==rows[9].groupID
                  && rows[6].groupID!=rows[8].groupID);
        check(okS1, "S1: exact group membership preserved across bad hashes");

        // S12: keepMask leaving only 1 image in each group (kept==2, comparisons==0)
        dupesClearPairs();
        dupesPairsList.push_back({9, 8, 0, QPV_MSD_NONE});
        dupesPairsMSD = 1;
        check(dupesQueryBegin(sql.c_str(), 1, 0, 1, 0, 0, 0, 1, 0, 1)==1, "S12: query restarts");
        while (dupesQueryStep(100) > 0) {}
        std::vector<unsigned char> onlySingles(dupesQueryRowCount(), 0);
        if (onlySingles.size() >= 3)
        {
           onlySingles[0] = 1;   // 1 from group 1
           onlySingles[2] = 1;   // 1 from group 2 -> kept==2, comparisons==0
        }
        check(dupesScanBuildFromQuery(onlySingles.data(), (UINT)onlySingles.size(), 0)==0,
              "S12: all-singleton keepMask returns 0 without starting a no-op sweep");
        check(dupesScanState.phase==5 && dupesScanState.groups==0 && dupesScanState.total==0,
              "S12: all-singleton build sets phase=5, groups=0, total=0");
        check(dupesPairCount()==1 && dupesHaveMSD()==1 && !dupesHasSavedPairs,
              "S12: all-singleton build leaves prior pairs cache untouched");
        dupesClearPairs();
    }

    // S7: near-INT64_MAX integers without UB, plus keyCount >= 32 nocaseMask shift guard
    {
        const std::wstring sqlInt =
            L"SELECT imgidu, fullPath, imgmegapix, fsize, bigkey AS k0"
            L" FROM images WHERE imgidu IN (1,2,3,10,11,13,14) ORDER BY k0, imgmegapix, fsize";
        check(dupesQueryBegin(sqlInt.c_str(), 1, 0, 0, 0, 0, 0, 1, 0, 1)==1, "S7: INT64_MAX query begins");
        while (dupesQueryStep(100) > 0) {}
        check(dupesQueryRowCount()==6 && dupesQueryGroupCount()==3,
              "S7: INT64_MAX, INT64_MIN, and 2^54 group accurately (INT64_MAX-1 stays distinct)");

        // 34 key columns with nocaseMask=1u: column 32 (txt) must NOT inherit bit 0 (no UB shift)
        std::string sel34 = "SELECT imgidu, fullPath, imgmegapix, fsize";
        std::string ord34;
        for (int k = 0; k < 32; k++) {
            sel34 += ", 1 AS k" + std::to_string(k);
            if (k) ord34 += ", ";
            ord34 += "k" + std::to_string(k);
        }
        sel34 += ", txt AS k32, 1 AS k33 FROM images WHERE imgidu IN (13, 14) ORDER BY " + ord34 + ", k32, k33";
        const std::wstring wSel34 = widen(sel34);
        check(dupesQueryBegin(wSel34.c_str(), 34, 1u, 0, 0, 0, 0, 1, 0, 1)==1, "S7: 34-key query begins");
        while (dupesQueryStep(100) > 0) {}
        check(dupesQueryRowCount()==0 && dupesQueryGroupCount()==0,
              "S7: keyCount>=32 does not wrap nocaseMask shift onto column 32");
    }

    // S9: decodeFingerprintBytes rejects 32-bit UINT wraparound
    {
        dupesPixStride = 4;
        dupesPixScale = 1;
        dupesPixData.assign(16, 0);
        dupesPixOK.assign(4, 0);
        const unsigned char raw[4] = {10, 20, 30, 40};
        decodeFingerprintBytes(raw, 0xFFFFFFFFu, 1);
        check(dupesPixOK[0]==0, "S9: decodeFingerprintBytes rejects UINT wraparound");
        dupesPixData.clear(); dupesPixOK.clear(); dupesPixStride = 0;
    }

    // S6 + S5: dupesHashStep returns -1 on SQLITE_INTERRUPT (not 0) and handles overflow batch
    if (SQ.progress_handler!=NULL)
    {
        qeExec(db, "UPDATE images SET dHash=NULL WHERE imgidu IN (1,2,3)");
        const std::wstring sel = L"SELECT images.imgidu, p.small FROM images"
                                 L" JOIN imagesPixels AS p ON p.imgidu=images.imgidu"
                                 L" WHERE dHash IS NULL AND images.imgidu>?2 ORDER BY images.imgidu LIMIT ?1";
        const std::wstring upd = L"UPDATE images SET dHash=?1 WHERE imgidu=?2";
        check(dupesHashBegin(db, sel.c_str(), upd.c_str(), 2, 72, 1, 1)==1, "S6: dupesHashBegin prepares");
        SQ.progress_handler(db, 1, qeInterruptNow, NULL);
        const int rInt = dupesHashStep(64);
        SQ.progress_handler(db, 0, NULL, NULL);
        wchar_t err[256] = {};
        const int elen = dupesEngineLastError(err, 256);
        check(rInt==-1 && elen > 0, "S6: dupesHashStep returns -1 with message on SQLITE_INTERRUPT");
        // Resuming after clearing interrupt still hashes all 3 rows because cursor was restored
        while (dupesHashStep(64) > 0) {}
        check(dupesHashWrittenCount()==3, "S6: cursor restored after interrupt so resuming hashes all rows");
        dupesHashEnd();
    }

    // S3: stale error cleared on dupesEngineInit() + concurrent dupesEngineCancel() vs Init/Release
    {
        check(dupesEngineInit(L"/nonexistent/path/that/cannot/open.sldb")==0, "S3: bad path sets error");
        wchar_t err[256] = {};
        check(dupesEngineLastError(err, 256) > 0, "S3: bad path left an error message");
        check(dupesEngineInit(NULL)==0, "S3: dupesEngineInit(NULL) fails");
        check(dupesEngineLastError(err, 256)==0, "S3: dupesEngineInit(NULL) cleared stale error");

        // Re-init on already-open DB + concurrent cancel stress test
        std::atomic<bool> stopCancel(false);
        std::thread canceler([&stopCancel]() {
            while (!stopCancel.load(std::memory_order_relaxed))
                dupesEngineCancel();
        });
        int initOk = 0;
        for (int i = 0; i < 80; i++)
        {
            if (dupesEngineInit(wScratch.c_str())==1)
               initOk++;
            if (i % 3 == 0)
               dupesEngineRelease();
        }
        stopCancel.store(true, std::memory_order_relaxed);
        canceler.join();
        check(initOk==80, "S3: concurrent dupesEngineCancel during Init/Release loop succeeds safely");
    }

    dupesEngineRelease();
    SQ.close_v2(db);
    remove(scratch.c_str());

    // Re-open the main test database for callers that follow
    const std::wstring wmain = widen(dbPath);
    dupesEngineInit(wmain.c_str());
}

// End-to-end check against real SQLite for Commit 3 features:
//   - orientation-invariant aspect ratio SQL folding (4:3 portrait vs 3:4 landscape),
//   - minQuality filtering via dupesGradientQuality() dropping flat/blank images,
//   - hasPix=3 (transient p.big) keeping dupesPixData empty while computing dihedral hashes,
//   - keepMask compaction of dupesScanDihedral & dupesScanInvDihedral in dupesScanBuildFromQuery(),
//   - hasPix=2 (ZNCC) scoring rotated+brightness-shifted and rotated+inverted copies at 0.
static void dihedralQualityAndZnccEndToEnd(const char *dbPath) {
    const std::string scratch = std::string(dbPath) + ".dih";
    remove(scratch.c_str());
    sqlite3 *db = NULL;
    if (SQ.open_v2(scratch.c_str(), &db, SQLITE_OPEN_READWRITE | 0x00000004, NULL)!=SQLITE_OK || db==NULL)
    {
        printf("    could not create the dihedral/ZNCC scratch database\n");
        failures++;
        return;
    }

    // Build a textured 32x32 image A (values in [20..120] so 2*v+15 never clips),
    // B = Rot90 CW(A) with linear brightness+contrast shift, C = Rot270 CW(A) inverted,
    // D = another distinct textured image (to verify keepMask drops row 0 and shifts indices),
    // F1, F2 = flat grey images (gradient quality 0).
    std::vector<unsigned char> imgD(1024), imgA(1024), imgB(1024), imgC(1024), flat1(1024, 128), flat2(1024, 130);
    for (int y = 0; y < 32; y++)
    {
        for (int x = 0; x < 32; x++)
        {
            const int idx = y * 32 + x;
            const double a = 70.0 + 45.0 * sin(0.31 * x + 0.19 * y) * cos(0.23 * y - 0.11 * x)
                           + 15.0 * (((x / 4 + y / 4) & 1) ? 1.0 : -1.0);
            int av = (int)(a + 0.5);
            if (av < 20) av = 20; else if (av > 110) av = 110;
            imgA[idx] = (unsigned char)av;

            const double d = 128.0 + 90.0 * cos(0.47 * x - 0.37 * y + 1.2);
            int dv = (int)(d + 0.5);
            if (dv < 0) dv = 0; else if (dv > 255) dv = 255;
            imgD[idx] = (unsigned char)dv;
        }
    }
    unsigned char tmp[1024];
    dupesTransform32(imgA.data(), tmp, 5); // Rot90 CW
    for (int i = 0; i < 1024; i++) imgB[i] = (unsigned char)(2 * tmp[i] + 15);
    dupesTransform32(imgA.data(), tmp, 6); // Rot270 CW
    for (int i = 0; i < 1024; i++) imgC[i] = (unsigned char)(255 - tmp[i]);

    std::string setup =
        "CREATE TABLE images (imgidu INTEGER PRIMARY KEY, fullPath TEXT, imgmegapix REAL, fsize INT,"
        " imgwidth INT, imgheight INT, imgwhratio FLOAT AS (round(cast(imgwidth AS float)/imgheight, 5)),"
        " isDeleted INT, pHash TEXT);"
        "CREATE TABLE imagesPixels (imgidu INTEGER PRIMARY KEY, big BLOB);";
    auto addRow = [&](int id, const char *name, int w, int h, int fsz, const std::vector<unsigned char> &big) {
        char sql[256];
        snprintf(sql, sizeof(sql),
                 "INSERT INTO images (imgidu, fullPath, imgmegapix, fsize, imgwidth, imgheight, isDeleted, pHash)"
                 " VALUES (%d, '%s', 24.0, %d, %d, %d, 0, NULL);",
                 id, name, fsz, w, h);
        setup += sql;
        setup += "INSERT INTO imagesPixels VALUES (" + std::to_string(id) + ", X'" + qeHex(big) + "');";
    };
    // Use 3:2 DSLR dimensions (6000x4000 vs 4000x6000) at Exact precision (5 decimals):
    // round(4000/6000, 5) = 0.66667, whose reciprocal 1/0.66667 = 1.49999 != 1.50000;
    // computing directly from imgwidth/imgheight lands portrait and landscape in the exact same group.
    // Row 1 (D, portrait) sorts first so dropping it via keepMask forces compaction of dihedral arrays.
    addRow(1, "drop_me.jpg",      4000, 6000, 1000, imgD);
    addRow(2, "orig_land.jpg",    6000, 4000, 2000, imgA);
    addRow(3, "rot90_bright.jpg", 4000, 6000, 3000, imgB);
    addRow(4, "rot270_inv.jpg",   4000, 6000, 4000, imgC);
    addRow(5, "flat1.jpg",        6000, 4000, 5000, flat1);
    addRow(6, "flat2.jpg",        6000, 4000, 6000, flat2);

    check(SQ.exec!=NULL && SQ.exec(db, setup.c_str(), NULL, NULL, NULL)==SQLITE_OK,
          "dihedral/ZNCC: populate scratch database");

    // Generate pHashes through dupesHashBegin/Step
    const std::wstring psel = widen("SELECT images.imgidu, p.big FROM images INNER JOIN imagesPixels p ON p.imgidu=images.imgidu WHERE images.isDeleted=0 AND p.big IS NOT NULL AND pHash IS NULL AND images.imgidu>?2 ORDER BY images.imgidu LIMIT ?1;");
    const std::wstring pupd = widen("UPDATE images SET pHash=?1 WHERE imgidu=?2;");
    check(dupesHashBegin(db, psel.c_str(), pupd.c_str(), 3, 1024, 1, 1)==1, "dihedral/ZNCC: dupesHashBegin");
    while (dupesHashStep(64)==1) {}
    dupesHashEnd();

    const std::wstring wScratch = widen(scratch);
    check(dupesEngineInit(wScratch.c_str())==1, "dihedral/ZNCC: open scratch database");

    // Single p.big column (shared by dihedral/ZNCC/quality + inverted negative) and exact
    // imgwidth/imgheight aspect folding at precision 5 (Exact).
    const std::wstring sql = widen(
        "SELECT images.imgidu, fullPath, imgmegapix, fsize, pHash, p.big,"
        " Round(CASE WHEN imgwidth>0 AND imgheight>0 THEN CASE WHEN imgwidth<imgheight THEN cast(imgheight AS float)/imgwidth ELSE cast(imgwidth AS float)/imgheight END ELSE imgwhratio END, 5) AS k0"
        " FROM images INNER JOIN imagesPixels p ON p.imgidu=images.imgidu"
        " WHERE images.isDeleted=0 AND ifnull(pHash, '')!=''"
        " ORDER BY k0, imgmegapix, fsize;");

    // Reject duplicate p.big column layout when hasPix already supplies p.big for negKind >= 3
    const std::wstring dupBigSql = widen(
        "SELECT images.imgidu, fullPath, imgmegapix, fsize, pHash, p.big, p.big, 1 AS k0"
        " FROM images INNER JOIN imagesPixels p ON p.imgidu=images.imgidu ORDER BY k0;");
    check(dupesQueryBeginEx(dupBigSql.c_str(), 1, 0, 1, 0, 3, 1024, 1, 3, 1, 1, 20)==0,
          "dupesQueryBeginEx rejects redundant duplicate p.big column when negKind >= 3");

    // Pass 1: hasPix=3 (transient p.big), dihedral=1, minQuality=20, negKind=3
    check(dupesQueryBeginEx(sql.c_str(), 1, 0, 1, 0, /*hasPix=transient*/ 3, 1024, 1, /*negKind*/ 3, 1, /*dihedral*/ 1, /*minQuality*/ 20)==1,
          "dihedral/ZNCC: dupesQueryBeginEx(hasPix=3, dihedral=1, minQuality=20)");
    while (dupesQueryStep(100)==1) {}
    check(dupesQueryRowCount()==4, "minQuality=20 drops both flat images while folding 3:2 & 2:3 at Exact precision");
    check(dupesPixData.empty(), "hasPix=3 allocates zero pixel RAM in dupesPixData");
    check(dupesScanDihedral.size()==4*7 && dupesScanInvDihedral.size()==4*7,
          "dupesQueryStep populates dihedral and invDihedral for all 4 kept rows");

    // Drop row 0 ("drop_me.jpg") via keepMask -> forces in-place compaction of dihedral arrays
    const unsigned char keep[4] = {0, 1, 1, 1};
    check(dupesScanBuildFromQuery(keep, 4, 100)==1, "dupesScanBuildFromQuery compacts dihedral arrays under keepMask");
    check(dupesScanDihedral.size()==3*7 && dupesScanInvDihedral.size()==3*7,
          "compacted dihedral and invDihedral match surviving row count");
    while (dupesScanStep(/*thr*/ 2, 0, 0, /*inv*/ 1, /*dihedral*/ 2, 100)) {}
    check(dupesHaveMSD()==0, "transient hasPix=3 leaves dupesHaveMSD() == 0");
    bool hitAB = false, hitAC = false;
    for (size_t i = 0; i < dupesPairsList.size(); i++) {
        const DupePairRec &p = dupesPairsList[i];
        // Surviving rows are A (id 101), B (id 102), C (id 103)
        if (((p.idA==102 && p.idB==101) || (p.idA==101 && p.idB==102)) && p.hamDist==0) hitAB = true;
        if (((p.idA==103 && p.idB==101) || (p.idA==101 && p.idB==103)) && p.hamDist==0) hitAC = true;
    }
    check(hitAB && hitAC, "compacted dihedral+invDihedral sweep matches Rot90+bright and Rot270+inv at Hamming 0");
    dupesScanEnd();

    // Pass 2: hasPix=2 (ZNCC stored), dihedral=1, minQuality=20, negKind=3
    check(dupesQueryBeginEx(sql.c_str(), 1, 0, 1, 0, /*hasPix=ZNCC*/ 2, 1024, 1, /*negKind*/ 3, 1, /*dihedral*/ 1, /*minQuality*/ 20)==1,
          "dihedral/ZNCC: dupesQueryBeginEx(hasPix=2 ZNCC, dihedral=1, minQuality=20)");
    while (dupesQueryStep(100)==1) {}
    check(dupesScanBuildFromQuery(keep, 4, 100)==1, "dupesScanBuildFromQuery compacts ZNCC pixels + dihedral arrays");
    while (dupesScanStep(/*thr*/ 2, 0, 0, /*inv*/ 1, /*dihedral*/ 2, 100)) {}
    check(dupesHaveMSD()==2, "hasPix=2 sweep reports dupesHaveMSD() == 2 (ZNCC)");
    bool znccAB = false, znccAC = false;
    for (size_t i = 0; i < dupesPairsList.size(); i++) {
        const DupePairRec &p = dupesPairsList[i];
        if (((p.idA==102 && p.idB==101) || (p.idA==101 && p.idB==102)) && p.hamDist==0 && p.mse==0) znccAB = true;
        if (((p.idA==103 && p.idB==101) || (p.idA==101 && p.idB==103)) && p.hamDist==0 && p.mse==0) znccAC = true;
    }
    check(znccAB && znccAC, "ZNCC scores Rot90+brightness/contrast and Rot270+inverted pairs at distance 0");
    check(dupesApplyFilter(0, 1, 0, 10, 0, 0, NULL, 0)==3, "dupesApplyFilter keeps all 3 images under ZNCC threshold 10");
    dupesClearPairs();

    // Pass 3: minQuality=0 keeps the flat images too (proves minQuality actually filtered them)
    check(dupesQueryBeginEx(sql.c_str(), 1, 0, 1, 0, 3, 1024, 1, 3, 1, 1, /*minQuality*/ 0)==1,
          "dihedral/ZNCC: minQuality=0 prepares cleanly");
    while (dupesQueryStep(100)==1) {}
    check(dupesQueryRowCount()==6, "minQuality=0 keeps all 6 rows including the two flat images");

    // Pass 4: stale/pre-AC stored pHash in DB must still match in dihedral mode because
    // dupesQueryStep() syncs the identity hash to fresh all8[0] from p.big.
    dupesEngineRelease();
    check(SQ.exec(db, "UPDATE images SET pHash='deadbeefcafebabe' WHERE imgidu=2;", NULL, NULL, NULL)==SQLITE_OK,
          "dihedral/ZNCC: poison row 2 stored pHash to simulate stale pre-AC DB");
    check(dupesEngineInit(wScratch.c_str())==1, "dihedral/ZNCC: reopen after stale pHash update");
    check(dupesQueryBeginEx(sql.c_str(), 1, 0, 1, 0, 3, 1024, 1, 3, 1, 1, 20)==1,
          "dihedral/ZNCC: prepare with stale stored pHash");
    while (dupesQueryStep(100)==1) {}
    check(dupesScanBuildFromQuery(keep, 4, 100)==1, "dihedral/ZNCC: build scan with stale stored pHash");
    while (dupesScanStep(2, 0, 0, 1, 2, 100)) {}
    bool staleAB = false, staleAC = false;
    for (size_t i = 0; i < dupesPairsList.size(); i++) {
        const DupePairRec &p = dupesPairsList[i];
        if (((p.idA==102 && p.idB==101) || (p.idA==101 && p.idB==102)) && p.hamDist==0) staleAB = true;
        if (((p.idA==103 && p.idB==101) || (p.idA==101 && p.idB==103)) && p.hamDist==0) staleAC = true;
    }
    check(staleAB && staleAC, "dihedral mode syncs identity hash to all8[0], immune to stale stored pHash");
    dupesClearPairs();

    dupesEngineRelease();
    SQ.close_v2(db);
    remove(scratch.c_str());

    const std::wstring wmain = widen(dbPath);
    dupesEngineInit(wmain.c_str());
}

int main(int argc, char **argv) {
    const char *dbPath = (argc > 1) ? argv[1] : "testdb.sldb";

    const std::wstring wpath = widen(dbPath);
    if (!dupesEngineInit(wpath.c_str()))
    {
        printf("    could not open %s through sqlite-dynamic.h\n", dbPath);
        return 1;
    }
    printf("  sqlite3 bound at run time, threadsafe=%d\n", SQ.threadsafe ? SQ.threadsafe() : -1);

    // the reference connection, deliberately separate from the engine's
    std::vector<char> utf8(strlen(dbPath) + 1);
    memcpy(utf8.data(), dbPath, strlen(dbPath) + 1);
    if (SQ.open_v2(utf8.data(), &refDB, SQLITE_OPEN_READONLY, NULL)!=SQLITE_OK)
    {
        printf("    could not open the reference connection\n");
        return 1;
    }

    printf("  grouping\n");
    groupingMatchesSelfJoin(dbPath);
    printf("  candidate rows\n");
    rowsMatchTheDatabase();
    printf("  keep mask\n");
    keepMaskRecutsGroups();
    printf("  cancellation and bad input\n");
    cancelStopsTheQuery();
    rejectsBadInput();
    printf("  pairs cache across failed searches\n");
    pairsCacheSurvivesFailedSearch();
    printf("  audit regressions (S1, S3, S5, S6, S7, S9, S12)\n");
    auditRegressions(dbPath);
    printf("  colour negatives\n");
    negativesMeetTheirOriginals(dbPath);
    printf("  dihedral orientation, gradient quality, and ZNCC\n");
    dihedralQualityAndZnccEndToEnd(dbPath);
    // both query shapes, every time: the keyset cursor the interpreter sends this build,
    // and the plain LIMIT it falls back to for a qpvmain.dll without dupesHashHasKeyset()
    for ( int pass = 0 ; pass < 2 ; pass++)
    {
        const bool keyset = (pass==0);
        const char *shape = keyset ? "keyset cursor" : "plain LIMIT, as an older interpreter sends it";
        printf("  hash generation - %s\n", shape);
        hashGenerationWritesBack(dbPath, keyset);
        printf("  hash generation, unhashable fingerprints - %s\n", shape);
        hashGenerationSkipsShortFingerprints(dbPath, keyset);
        printf("  hash generation, a database refusing every write - %s\n", shape);
        hashGenerationEndsWhenWritesFail(dbPath, keyset);
    }

    dupesEngineRelease();
    SQ.close_v2(refDB);
    printf("\n  %s\n", failures ? "QUERY ENGINE TEST FAILED" : "query engine test passed");
    return failures ? 1 : 0;
}
