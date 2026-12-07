/*
    SPDX-FileCopyrightText: 2023 Volker Krause <vkrause@kde.org>
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

#ifndef KITINERARY_PLISTREADER_P_H
#define KITINERARY_PLISTREADER_P_H

#include <QByteArray>
#include <QMetaType>

#include <cstdint>
#include <optional>
#include <string_view>

class QVariant;

namespace KItinerary {

class PListReader;
struct PListTrailer;
enum class PListObjectType;

/** Property list UID object type. */
struct PListUid
{
public:
    uint64_t value;
};


/** Property list array objects. */
class PListArray
{
public:
    explicit PListArray();
    ~PListArray() = default;

    [[nodiscard]] uint64_t size() const;
    [[nodiscard]] uint64_t value(uint64_t index) const;
    [[nodiscard]] PListObjectType objectType(uint64_t index) const;
    [[nodiscard]] PListObjectType objectType(PListUid uid) const;
    [[nodiscard]] QVariant object(uint64_t index) const;
    [[nodiscard]] QVariant object(PListUid uid) const;

private:
    friend class PListReader;
    explicit PListArray(std::string_view data, const PListReader *reader);
    std::string_view m_data;
    const PListReader *m_reader = nullptr;
};

/** Property list dictionary objects. */
class PListDict
{
public:
    explicit PListDict();
    ~PListDict() = default;

    [[nodiscard]] uint64_t size() const;
    [[nodiscard]] uint64_t key(uint64_t index) const;
    [[nodiscard]] uint64_t value(uint64_t index) const;
    [[nodiscard]] std::optional<uint64_t> value(QLatin1StringView keyName) const;
    [[nodiscard]] QVariant object(QLatin1StringView keyName) const;

  private:
    friend class PListReader;
    explicit PListDict(std::string_view data, const PListReader *reader);
    std::string_view m_data;
    const PListReader *m_reader = nullptr;
};

/**
 * Reading of Apple binary property list data.
 * @see https://en.wikipedia.org/wiki/Property_list
 */
class PListReader
{
public:
    explicit PListReader(const QByteArray &data = {});
    ~PListReader();

    [[nodiscard]] bool isValid() const;

    /** Number of objects in the property list. */
    [[nodiscard]] uint64_t objectCount() const;
    /** Root object index. */
    [[nodiscard]] uint64_t rootObjectIndex() const;
    /** Data type of the object at @p index. */
    [[nodiscard]] PListObjectType objectType(uint64_t index) const;
    [[nodiscard]] QVariant object(uint64_t index) const;

    /** Unpack NSKeyedArchiver data to JSON. */
    [[nodiscard]] QJsonValue unpackKeyedArchive() const;

    /** Check whether the given data might be a binary property list. */
    static bool maybePList(const QByteArray &data);

private:
    friend class PListArray;
    friend class PListDict;

    [[nodiscard]] const PListTrailer* trailer() const;
    /** Offset into the data for object at @p index. */
    [[nodiscard]] uint64_t objectOffset(uint64_t index) const;
    [[nodiscard]] uint64_t readBigEndianNumber(uint64_t offset, int size) const;
    [[nodiscard]] uint64_t readBigEndianInteger(uint64_t &offset) const;
    [[nodiscard]] uint64_t readContainerSize(uint64_t &offset, uint8_t marker) const;
    [[nodiscard]] std::string_view view(uint64_t offset, uint64_t size) const;
    [[nodiscard]] uint64_t readObjectRef(std::string_view data, uint64_t index) const;

    [[nodiscard]] std::optional<QJsonValue> unpackKeyedArchiveRecursive(PListUid uid, const PListArray &objects, int depthBudget = 50) const;

    QByteArray m_data;
};

}

Q_DECLARE_METATYPE(KItinerary::PListUid)
Q_DECLARE_METATYPE(KItinerary::PListArray)
Q_DECLARE_METATYPE(KItinerary::PListDict)
Q_DECLARE_METATYPE(KItinerary::PListReader)

#endif // KITINERARY_PLISTREADER_P_H
