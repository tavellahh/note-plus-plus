// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "Compare.h"

#include <QHash>
#include <QString>

namespace
{

QString normalised(const QByteArray &line, const CompareOptions &options)
{
    QString text = QString::fromUtf8(line);
    if (options.ignoreWhitespace) {
        QString compact;
        compact.reserve(text.size());
        for (const QChar c : std::as_const(text)) {
            if (!c.isSpace()) {
                compact += c;
            }
        }
        text = compact;
    }
    if (options.ignoreCase) {
        text = text.toCaseFolded();
    }
    return text;
}

bool ignorable(const QByteArray &line, const CompareOptions &options)
{
    return options.ignoreEmptyLines && line.trimmed().isEmpty();
}

} // namespace

QList<QPair<int, int>> Compare::matches(const QVector<quint64> &a, const QVector<quint64> &b)
{
    QList<QPair<int, int>> result;
    const int n = static_cast<int>(a.size());
    const int m = static_cast<int>(b.size());

    // Common beginning and end first: they are cheap and usually most of it.
    int prefix = 0;
    while (prefix < n && prefix < m && a[prefix] == b[prefix]) {
        ++prefix;
    }
    int suffix = 0;
    while (suffix < n - prefix && suffix < m - prefix && a[n - 1 - suffix] == b[m - 1 - suffix]) {
        ++suffix;
    }

    for (int i = 0; i < prefix; ++i) {
        result.append({i, i});
    }

    // Myers' O(ND) algorithm on the middle part. trace[d] keeps the furthest
    // x reached on each diagonal k in [-d, d] before step d.
    const int an = n - prefix - suffix;
    const int bm = m - prefix - suffix;
    auto A = [&](int i) { return a[prefix + i]; };
    auto B = [&](int j) { return b[prefix + j]; };

    QList<QPair<int, int>> middle;
    if (an > 0 && bm > 0) {
        const int max = an + bm;
        QVector<int> v(2 * max + 3, 0);
        const int offset = max + 1;
        QList<QVector<int>> trace;
        int found = -1;

        for (int d = 0; d <= max && found < 0; ++d) {
            trace.append(v.mid(offset - d, 2 * d + 1));
            for (int k = -d; k <= d; k += 2) {
                int x = (k == -d || (k != d && v[offset + k - 1] < v[offset + k + 1])) ? v[offset + k + 1]
                                                                                     : v[offset + k - 1] + 1;
                int y = x - k;
                while (x < an && y < bm && A(x) == B(y)) {
                    ++x;
                    ++y;
                }
                v[offset + k] = x;
                if (x >= an && y >= bm) {
                    found = d;
                    break;
                }
            }
        }

        int x = an;
        int y = bm;
        for (int d = found; d > 0; --d) {
            const QVector<int> &before = trace[d];
            auto at = [&](int k) { return before[k + d]; };
            const int k = x - y;
            const int previousK = (k == -d || (k != d && at(k - 1) < at(k + 1))) ? k + 1 : k - 1;
            const int previousX = at(previousK);
            const int previousY = previousX - previousK;
            while (x > previousX && y > previousY) {
                middle.prepend({x - 1, y - 1});
                --x;
                --y;
            }
            x = previousX;
            y = previousY;
        }
        while (x > 0 && y > 0) {
            middle.prepend({x - 1, y - 1});
            --x;
            --y;
        }
    }

    for (const auto &pair : std::as_const(middle)) {
        result.append({pair.first + prefix, pair.second + prefix});
    }
    for (int i = suffix; i > 0; --i) {
        result.append({n - i, m - i});
    }
    return result;
}

CompareResult Compare::lines(const QList<QByteArray> &left, const QList<QByteArray> &right, const CompareOptions &options)
{
    CompareResult result;
    result.left.fill(LineKind::Same, left.size());
    result.right.fill(LineKind::Same, right.size());
    result.leftPadding.fill(0, left.size());
    result.rightPadding.fill(0, right.size());

    // Lines that are ignored take no part in the matching.
    QVector<quint64> a;
    QVector<quint64> b;
    QVector<int> aLine;
    QVector<int> bLine;
    QHash<QString, quint64> ids;
    auto id = [&](const QByteArray &line) {
        const QString key = normalised(line, options);
        auto found = ids.constFind(key);
        if (found == ids.constEnd()) {
            found = ids.insert(key, static_cast<quint64>(ids.size()));
        }
        return found.value();
    };
    for (int i = 0; i < left.size(); ++i) {
        if (!ignorable(left[i], options)) {
            a.append(id(left[i]));
            aLine.append(i);
        }
    }
    for (int i = 0; i < right.size(); ++i) {
        if (!ignorable(right[i], options)) {
            b.append(id(right[i]));
            bLine.append(i);
        }
    }

    QList<QPair<int, int>> anchors;
    for (const auto &pair : matches(a, b)) {
        anchors.append({aLine[pair.first], bLine[pair.second]});
    }
    anchors.append({static_cast<int>(left.size()), static_cast<int>(right.size())});   // end sentinel

    // Walk the gaps between matching lines. Each gap holds the lines that
    // differ; the shorter side gets blank padding so both have the same height.
    int previousLeft = -1;
    int previousRight = -1;
    for (const auto &[leftAnchor, rightAnchor] : std::as_const(anchors)) {
        QVector<int> gapLeft;
        QVector<int> gapRight;
        for (int i = previousLeft + 1; i < leftAnchor; ++i) {
            if (!ignorable(left[i], options)) {
                gapLeft.append(i);
            }
        }
        for (int i = previousRight + 1; i < rightAnchor; ++i) {
            if (!ignorable(right[i], options)) {
                gapRight.append(i);
            }
        }

        if (!gapLeft.isEmpty() || !gapRight.isEmpty()) {
            const int pairs = static_cast<int>(qMin(gapLeft.size(), gapRight.size()));
            for (int i = 0; i < pairs; ++i) {
                result.left[gapLeft[i]] = LineKind::Changed;
                result.right[gapRight[i]] = LineKind::Changed;
                result.changedPairs.append({gapLeft[i], gapRight[i]});
                ++result.changed;
            }
            for (int i = pairs; i < gapLeft.size(); ++i) {
                result.left[gapLeft[i]] = LineKind::Removed;
                ++result.removed;
            }
            for (int i = pairs; i < gapRight.size(); ++i) {
                result.right[gapRight[i]] = LineKind::Added;
                ++result.added;
            }
            result.blocks.append({gapLeft.isEmpty() ? previousLeft + 1 : gapLeft.first(),
                                  gapRight.isEmpty() ? previousRight + 1 : gapRight.first()});
        }

        // Make both sides the same height up to the anchor, counting every
        // line in the gap, ignored ones included.
        const int heightLeft = leftAnchor - previousLeft - 1;
        const int heightRight = rightAnchor - previousRight - 1;
        const int missing = heightLeft - heightRight;
        if (missing > 0) {
            const int under = rightAnchor - 1;
            if (under >= 0) {
                result.rightPadding[under] += missing;
            }
            else {
                result.rightTopPadding += missing;
            }
        }
        else if (missing < 0) {
            const int under = leftAnchor - 1;
            if (under >= 0) {
                result.leftPadding[under] += -missing;
            }
            else {
                result.leftTopPadding += -missing;
            }
        }

        previousLeft = leftAnchor;
        previousRight = rightAnchor;
    }
    return result;
}

void Compare::changedSpan(const QByteArray &a, const QByteArray &b, int *startA, int *endA, int *startB, int *endB)
{
    int prefix = 0;
    while (prefix < a.size() && prefix < b.size() && a[prefix] == b[prefix]) {
        ++prefix;
    }
    // Do not split a UTF-8 character.
    while (prefix > 0 && (static_cast<unsigned char>(a[prefix]) & 0xC0) == 0x80) {
        --prefix;
    }
    int suffix = 0;
    while (suffix < a.size() - prefix && suffix < b.size() - prefix
           && a[a.size() - 1 - suffix] == b[b.size() - 1 - suffix]) {
        ++suffix;
    }
    while (suffix > 0 && a.size() - suffix < a.size() && (static_cast<unsigned char>(a[a.size() - suffix]) & 0xC0) == 0x80) {
        --suffix;
    }
    *startA = prefix;
    *endA = static_cast<int>(a.size()) - suffix;
    *startB = prefix;
    *endB = static_cast<int>(b.size()) - suffix;
}
