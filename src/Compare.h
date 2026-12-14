// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#pragma once

#include <QByteArray>
#include <QList>
#include <QPair>
#include <QVector>

struct CompareOptions
{
    bool ignoreWhitespace = false;
    bool ignoreCase = false;
    bool ignoreEmptyLines = false;
};

enum class LineKind { Same, Added, Removed, Changed };

// The result of comparing two texts line by line. "Left" is the original,
// "right" the new version: lines only on the left are Removed, lines only on
// the right are Added, and a removed line facing an added one is Changed.
struct CompareResult
{
    QVector<LineKind> left;
    QVector<LineKind> right;

    // Blank lines to show under a line so the two sides stay level, and the
    // ones that would be needed above the first line (which cannot be shown).
    QVector<int> leftPadding;
    QVector<int> rightPadding;
    int leftTopPadding = 0;
    int rightTopPadding = 0;

    // Where each block of differences starts on each side, in order.
    QList<QPair<int, int>> blocks;

    // Changed lines facing each other, for marking the characters that differ.
    QList<QPair<int, int>> changedPairs;

    int added = 0;
    int removed = 0;
    int changed = 0;

    bool identical() const { return added == 0 && removed == 0 && changed == 0; }
};

namespace Compare
{
    CompareResult lines(const QList<QByteArray> &left, const QList<QByteArray> &right, const CompareOptions &options);

    // Matching lines of two sequences (longest common subsequence, Myers).
    QList<QPair<int, int>> matches(const QVector<quint64> &a, const QVector<quint64> &b);

    // The part of two lines that differs, as [start, end) byte offsets in
    // each, after their common beginning and end.
    void changedSpan(const QByteArray &a, const QByteArray &b, int *startA, int *endA, int *startB, int *endB);
}
