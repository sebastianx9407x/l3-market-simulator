#pragma once

#include <array>
#include <cstdint>
#include <ostream>
#include <string_view>
#include <type_traits>

namespace itch {

enum class MessageType : char {
    // System/Reference
    SystemEvent               = 'S',
    StockDirectory            = 'R',
    StockTradingAction        = 'H',
    RegSHORestriction         = 'Y',
    MarketParticipantPosition = 'L',
    MWCBDeclineLevel          = 'V',
    MWCBStatus                = 'W',
    IPOQuotingPeriodUpdate    = 'K',
    OperationalHalt           = 'h',

    // Order
    AddOrder               = 'A',
    AddOrderMPID           = 'F',
    OrderExecuted          = 'E',
    OrderExecutedWithPrice = 'C',
    OrderCancel            = 'X',
    OrderDelete            = 'D',
    OrderReplace           = 'U',

    // Trade
    NonCrossTrade = 'P',
    CrossTrade    = 'Q',
    BrokenTrade   = 'B',

    // Other
    NOII                      = 'I',
    RPII                      = 'N',
    LULDAuctionCollar         = 'J',
    DirectListingCapitalRaise = 'O',
};

using Authenticity            = char;
using BreachedLevel           = char;
using BuySellIndicator        = char;
using Count                   = uint32_t;
using CrossType               = char;
using ETPFlag                 = char;
using EventCode               = char;
using ExecutedShares          = uint32_t;
using FinancialStatus         = char;
using ImbalanceDirection      = char;
using InterestFlag            = char;
using InverseIndicator        = char;
using IPOFlag                 = char;
using IssueClassification     = char;
using IssueSubType            = std::array<char, 2>;
using LULDRefPriceTier        = char;
using LeverageFactor          = uint32_t;
using MarketCategory          = char;
using MarketCode              = char;
using MarketMakerMode         = char;
using MarketParticipantState  = char;
using MatchNumber             = uint64_t;
using MPID                    = std::array<char, 4>;
using OpenEligibilityStatus   = char;
using OperationalHaltAction   = char;
using OrderReferenceNumber    = uint64_t;
using Price4Points            = uint32_t;
using Price8Points            = uint64_t;
using PriceVariationIndicator = char;
using PrimaryMarketMaker      = char;
using Printable               = char;
using Reason                  = std::array<char, 4>;
using RegSHOAction            = char;
using Reserved                = char;
using RoundLotsOnly           = char;
using Seconds                 = uint32_t;
using Shares4                 = uint32_t;
using Shares8                 = uint64_t;
using ShortSaleThreshold      = char;
using Stock                   = std::array<char, 8>;
using StockLocate             = uint16_t;
using Timestamp               = uint64_t;
using TrackingNumber          = uint16_t;
using TradingState            = char;
using IPOQuotationQualifier   = char;

// ============================================================
// System/Reference Messages
// ============================================================

/// @brief 'S' — System Event Message (12 bytes)
struct SystemEvent {
    MessageType    messageType;    ///< 'S'
    StockLocate    stockLocate;    ///< Always 0 (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    EventCode      eventCode;      ///< 'O','S','Q','M','E','C' (1)
};

/// @brief 'R' — Stock Directory Message (39 bytes)
struct StockDirectory {
    MessageType     messageType;    ///< 'R'
    StockLocate     stockLocate;    ///< Locate code for the security (2)
    TrackingNumber  trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp       timestamp;      ///< Nanoseconds since midnight (6)
    Stock           stock;          ///< Stock symbol, right padded (8)
    MarketCategory  marketCategory; ///< 'Q','G','S','N','A','P','Z','V',' ' (1)
    FinancialStatus financialStatus;         ///< 'N','D','E','Q','S', etc. (1)
    Shares4         roundLotSize;            ///< Shares per round lot (4)
    RoundLotsOnly   roundLotsOnly;           ///< 'Y' or 'N' (1)
    IssueClassification issueClassification; ///< Security class (1)
    IssueSubType        issueSubType;        ///< Security sub-type (2)
    Authenticity        authenticity;        ///< 'P' Live, 'T' Test (1)
    ShortSaleThreshold  shortSaleThreshold;  ///< 'Y','N',' ' (1)
    IPOFlag             ipoFlag;             ///< 'Y','N',' ' (1)
    LULDRefPriceTier    luldRefPriceTier;    ///< '1','2',' ' (1)
    ETPFlag             etpFlag;             ///< 'Y','N',' ' (1)
    LeverageFactor   etpLeverageFactor; ///< Leverage factor, rounded down (4)
    InverseIndicator inverseIndicator;  ///< 'Y','N' (1)
};

/// @brief 'H' — Stock Trading Action Message (25 bytes)
struct StockTradingAction {
    MessageType    messageType;    ///< 'H'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Stock          stock;          ///< Stock symbol, right padded (8)
    TradingState
        tradingState;  ///< 'H' Halted, 'P' Paused, 'Q' Quote, 'T' Trading (1)
    Reserved reserved; ///< Reserved (1)
    Reason   reason;   ///< Trading action reason (4)
};

/// @brief 'Y' — Reg SHO Restriction Message (20 bytes)
struct RegSHORestriction {
    MessageType    messageType;    ///< 'Y'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Stock          stock;          ///< Stock symbol, right padded (8)
    RegSHOAction   regSHOAction;   ///< '0' None, '1' In effect, '2' Remains (1)
};

/// @brief 'L' — Market Participant Position Message (26 bytes)
struct MarketParticipantPosition {
    MessageType        messageType;    ///< 'L'
    StockLocate        stockLocate;    ///< Locate code for the security (2)
    TrackingNumber     trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp          timestamp;      ///< Nanoseconds since midnight (6)
    MPID               mpid;           ///< Market participant identifier (4)
    Stock              stock;          ///< Stock symbol, right padded (8)
    PrimaryMarketMaker primaryMarketMaker; ///< 'Y' Primary, 'N' Non-primary (1)
    MarketMakerMode    marketMakerMode;    ///< 'N','P','S','R','L' (1)
    MarketParticipantState marketParticipantState; ///< 'A','E','W','S','D' (1)
};

/// @brief 'V' — MWCB Decline Level Message (35 bytes)
struct MWCBDeclineLevel {
    MessageType    messageType;    ///< 'V'
    StockLocate    stockLocate;    ///< Always 0 (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Price8Points   level1;         ///< MWCB Level 1 value (8)
    Price8Points   level2;         ///< MWCB Level 2 value (8)
    Price8Points   level3;         ///< MWCB Level 3 value (8)
};

/// @brief 'W' — MWCB Status Message (12 bytes)
struct MWCBStatus {
    MessageType    messageType;    ///< 'W'
    StockLocate    stockLocate;    ///< Always 0 (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    BreachedLevel  breachedLevel;  ///< '1','2','3' (1)
};

/// @brief 'K' — IPO Quoting Period Update Message (28 bytes)
struct IPOQuotingPeriodUpdate {
    MessageType    messageType;    ///< 'K'
    StockLocate    stockLocate;    ///< Always 0 (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Stock          stock;          ///< Stock symbol, right padded (8)
    Seconds        ipoQuotationReleaseTime; ///< Seconds since midnight (4)
    IPOQuotationQualifier
        ipoQuotationReleaseQualifier; ///< 'A' Anticipated, 'C' Canceled (1)
    Price4Points ipoPrice;            ///< IPO price for net change calc (4)
};

/// @brief 'h' — Operational Halt Message (21 bytes)
struct OperationalHalt {
    MessageType    messageType;    ///< 'h'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Stock          stock;          ///< Stock symbol, right padded (8)
    MarketCode     marketCode;     ///< 'Q' Nasdaq, 'B' BX, 'X' PSX (1)
    OperationalHaltAction
        operationalHaltAction; ///< 'H' Halted, 'T' Resumed (1)
};

// ============================================================
// Order Messages
// ============================================================

/// @brief 'A' — Add Order, no MPID (36 bytes)
struct AddOrder {
    MessageType    messageType;    ///< 'A'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    OrderReferenceNumber orderReferenceNumber; ///< Unique reference number (8)
    BuySellIndicator     buySellIndicator;     ///< 'B' Buy, 'S' Sell (1)
    Shares4              shares; ///< Total shares in the order (4)
    Stock                stock;  ///< Stock symbol, right padded (8)
    Price4Points         price;  ///< Display price of the order (4)
};

/// @brief 'F' — Add Order with MPID (40 bytes)
struct AddOrderMPID {
    MessageType    messageType;    ///< 'F'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    OrderReferenceNumber orderReferenceNumber; ///< Unique reference number (8)
    BuySellIndicator     buySellIndicator;     ///< 'B' Buy, 'S' Sell (1)
    Shares4              shares;      ///< Total shares in the order (4)
    Stock                stock;       ///< Stock symbol, right padded (8)
    Price4Points         price;       ///< Display price of the order (4)
    MPID                 attribution; ///< Market participant identifier (4)
};

/// @brief 'E' — Order Executed Message (31 bytes)
struct OrderExecuted {
    MessageType    messageType;    ///< 'E'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    OrderReferenceNumber
        orderReferenceNumber;      ///< Reference number of executed order (8)
    ExecutedShares executedShares; ///< Number of shares executed (4)
    MatchNumber    matchNumber;    ///< Day-unique match number (8)
};

/// @brief 'C' — Order Executed with Price Message (36 bytes)
struct OrderExecutedWithPrice {
    MessageType    messageType;    ///< 'C'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    OrderReferenceNumber
        orderReferenceNumber;      ///< Reference number of executed order (8)
    ExecutedShares executedShares; ///< Number of shares executed (4)
    MatchNumber    matchNumber;    ///< Day-unique match number (8)
    Printable      printable;      ///< 'Y' Printable, 'N' Non-printable (1)
    Price4Points   executionPrice; ///< Price at which execution occurred (4)
};

/// @brief 'X' — Order Cancel Message (23 bytes)
struct OrderCancel {
    MessageType    messageType;    ///< 'X'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    OrderReferenceNumber
            orderReferenceNumber; ///< Reference number of the order (8)
    Shares4 cancelledShares;      ///< Shares removed from display size (4)
};

/// @brief 'D' — Order Delete Message (19 bytes)
struct OrderDelete {
    MessageType    messageType;    ///< 'D'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    OrderReferenceNumber
        orderReferenceNumber; ///< Reference number of the order (8)
};

/// @brief 'U' — Order Replace Message (35 bytes)
struct OrderReplace {
    MessageType    messageType;    ///< 'U'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    OrderReferenceNumber
        originalOrderReferenceNumber; ///< Original order reference number (8)
    OrderReferenceNumber newOrderReferenceNumber; ///< New reference number (8)
    Shares4              shares; ///< New total displayed quantity (4)
    Price4Points         price;  ///< New display price (4)
};

// ============================================================
// Trade Messages
// ============================================================

/// @brief 'P' — Non-Cross Trade Message (44 bytes)
struct NonCrossTrade {
    MessageType    messageType;    ///< 'P'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    OrderReferenceNumber orderReferenceNumber; ///< Always 0 since Dec 2010 (8)
    BuySellIndicator     buySellIndicator; ///< Always 'B' since Jul 2014 (1)
    Shares4              shares;           ///< Number of shares matched (4)
    Stock                stock;            ///< Stock symbol, right padded (8)
    Price4Points         price;            ///< Match price (4)
    MatchNumber          matchNumber;      ///< Day-unique match number (8)
};

/// @brief 'Q' — Cross Trade Message (40 bytes)
struct CrossTrade {
    MessageType    messageType;    ///< 'Q'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Shares8        shares;         ///< Shares matched in cross (8)
    Stock          stock;          ///< Stock symbol, right padded (8)
    Price4Points   crossPrice;     ///< Price at which the cross occurred (4)
    MatchNumber    matchNumber;    ///< Day-unique match number (8)
    CrossType      crossType; ///< 'O' Opening, 'C' Closing, 'H' IPO/Halt (1)
};

/// @brief 'B' — Broken Trade Message (19 bytes)
struct BrokenTrade {
    MessageType    messageType;    ///< 'B'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    MatchNumber    matchNumber;    ///< Match number of broken execution (8)
};

// ============================================================
// Other Messages
// ============================================================

/// @brief 'I' — NOII (Net Order Imbalance Indicator) Message (50 bytes)
struct NOII {
    MessageType    messageType;    ///< 'I'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Shares8        pairedShares; ///< Shares eligible to match at ref price (8)
    Shares8        imbalanceShares; ///< Shares not paired at ref price (8)
    ImbalanceDirection imbalanceDirection; ///< 'B','S','N','O','P' (1)
    Stock              stock;              ///< Stock symbol, right padded (8)
    Price4Points       farPrice;           ///< Clearing price, cross only (4)
    Price4Points       nearPrice; ///< Clearing price, cross+continuous (4)
    Price4Points currentReferencePrice; ///< Price for NOII calculation (4)
    CrossType    crossType;             ///< 'O','C','H','A' (1)
    PriceVariationIndicator
        priceVariationIndicator; ///< 'L','1'-'9','A','B','C',' ' (1)
};

/// @brief 'N' — RPII (Retail Price Improvement Indicator) Message (20 bytes)
struct RPII {
    MessageType    messageType;    ///< 'N'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Stock          stock;          ///< Stock symbol, right padded (8)
    InterestFlag   interestFlag; ///< 'B' Buy, 'S' Sell, 'A' Both, 'N' None (1)
};

/// @brief 'J' — LULD Auction Collar Message (35 bytes)
struct LULDAuctionCollar {
    MessageType    messageType;    ///< 'J'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Stock          stock;          ///< Stock symbol, right padded (8)
    Price4Points
        auctionCollarReferencePrice;      ///< Reference price for collars (4)
    Price4Points upperAuctionCollarPrice; ///< Upper collar threshold (4)
    Price4Points lowerAuctionCollarPrice; ///< Lower collar threshold (4)
    Count        auctionCollarExtension; ///< Number of extensions to reopen (4)
};

/// @brief 'O' — Direct Listing with Capital Raise Message (48 bytes)
struct DirectListingCapitalRaise {
    MessageType    messageType;    ///< 'O'
    StockLocate    stockLocate;    ///< Locate code for the security (2)
    TrackingNumber trackingNumber; ///< Nasdaq internal tracking number (2)
    Timestamp      timestamp;      ///< Nanoseconds since midnight (6)
    Stock          stock;          ///< Stock symbol, right padded (8)
    OpenEligibilityStatus
                 openEligibilityStatus; ///< 'Y' Eligible, 'N' Not eligible (1)
    Price4Points minimumAllowablePrice; ///< 20% below registration lower (4)
    Price4Points maximumAllowablePrice; ///< 80% above registration highest (4)
    Price4Points nearExecutionPrice;    ///< Ref price after volatility test (4)
    Timestamp    nearExecutionTime;     ///< Time near exec price was set (8)
    Price4Points lowerPriceRangeCollar; ///< 10% below near execution price (4)
    Price4Points upperPriceRangeCollar; ///< 10% above near execution price (4)
};

// ============================================================
// Printing
// ============================================================

template <size_t N>
inline std::string_view chars(const std::array<char, N>& arr) {
    return {arr.data(), N};
}

inline std::ostream& operator<<(std::ostream& os, MessageType mt) {
    return os << static_cast<char>(mt);
}

inline std::ostream& operator<<(std::ostream& os, const SystemEvent& msg) {
    return os << "SystemEvent {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", eventCode=" << msg.eventCode
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const StockDirectory& msg) {
    return os << "StockDirectory {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", stock=" << chars(msg.stock)
              << ", marketCategory=" << msg.marketCategory
              << ", financialStatus=" << msg.financialStatus
              << ", roundLotSize=" << msg.roundLotSize
              << ", roundLotsOnly=" << msg.roundLotsOnly
              << ", issueClassification=" << msg.issueClassification
              << ", issueSubType=" << chars(msg.issueSubType)
              << ", authenticity=" << msg.authenticity
              << ", shortSaleThreshold=" << msg.shortSaleThreshold
              << ", ipoFlag=" << msg.ipoFlag
              << ", luldRefPriceTier=" << msg.luldRefPriceTier
              << ", etpFlag=" << msg.etpFlag
              << ", etpLeverageFactor=" << msg.etpLeverageFactor
              << ", inverseIndicator=" << msg.inverseIndicator
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const StockTradingAction& msg) {
    return os << "StockTradingAction {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", stock=" << chars(msg.stock)
              << ", tradingState=" << msg.tradingState
              << ", reserved=" << msg.reserved
              << ", reason=" << chars(msg.reason)
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const RegSHORestriction& msg) {
    return os << "RegSHORestriction {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", stock=" << chars(msg.stock)
              << ", regSHOAction=" << msg.regSHOAction
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const MarketParticipantPosition& msg) {
    return os << "MarketParticipantPosition {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", mpid=" << chars(msg.mpid)
              << ", stock=" << chars(msg.stock)
              << ", primaryMarketMaker=" << msg.primaryMarketMaker
              << ", marketMakerMode=" << msg.marketMakerMode
              << ", marketParticipantState=" << msg.marketParticipantState
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const MWCBDeclineLevel& msg) {
    return os << "MWCBDeclineLevel {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", level1=" << msg.level1
              << ", level2=" << msg.level2
              << ", level3=" << msg.level3
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const MWCBStatus& msg) {
    return os << "MWCBStatus {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", breachedLevel=" << msg.breachedLevel
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const IPOQuotingPeriodUpdate& msg) {
    return os << "IPOQuotingPeriodUpdate {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", stock=" << chars(msg.stock)
              << ", ipoQuotationReleaseTime=" << msg.ipoQuotationReleaseTime
              << ", ipoQuotationReleaseQualifier=" << msg.ipoQuotationReleaseQualifier
              << ", ipoPrice=" << msg.ipoPrice
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const OperationalHalt& msg) {
    return os << "OperationalHalt {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", stock=" << chars(msg.stock)
              << ", marketCode=" << msg.marketCode
              << ", operationalHaltAction=" << msg.operationalHaltAction
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const AddOrder& msg) {
    return os << "AddOrder {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", orderReferenceNumber=" << msg.orderReferenceNumber
              << ", buySellIndicator=" << msg.buySellIndicator
              << ", shares=" << msg.shares
              << ", stock=" << chars(msg.stock)
              << ", price=" << msg.price
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const AddOrderMPID& msg) {
    return os << "AddOrderMPID {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", orderReferenceNumber=" << msg.orderReferenceNumber
              << ", buySellIndicator=" << msg.buySellIndicator
              << ", shares=" << msg.shares
              << ", stock=" << chars(msg.stock)
              << ", price=" << msg.price
              << ", attribution=" << chars(msg.attribution)
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const OrderExecuted& msg) {
    return os << "OrderExecuted {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", orderReferenceNumber=" << msg.orderReferenceNumber
              << ", executedShares=" << msg.executedShares
              << ", matchNumber=" << msg.matchNumber
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const OrderExecutedWithPrice& msg) {
    return os << "OrderExecutedWithPrice {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", orderReferenceNumber=" << msg.orderReferenceNumber
              << ", executedShares=" << msg.executedShares
              << ", matchNumber=" << msg.matchNumber
              << ", printable=" << msg.printable
              << ", executionPrice=" << msg.executionPrice
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const OrderCancel& msg) {
    return os << "OrderCancel {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", orderReferenceNumber=" << msg.orderReferenceNumber
              << ", cancelledShares=" << msg.cancelledShares
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const OrderDelete& msg) {
    return os << "OrderDelete {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", orderReferenceNumber=" << msg.orderReferenceNumber
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const OrderReplace& msg) {
    return os << "OrderReplace {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", originalOrderReferenceNumber=" << msg.originalOrderReferenceNumber
              << ", newOrderReferenceNumber=" << msg.newOrderReferenceNumber
              << ", shares=" << msg.shares
              << ", price=" << msg.price
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const NonCrossTrade& msg) {
    return os << "NonCrossTrade {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", orderReferenceNumber=" << msg.orderReferenceNumber
              << ", buySellIndicator=" << msg.buySellIndicator
              << ", shares=" << msg.shares
              << ", stock=" << chars(msg.stock)
              << ", price=" << msg.price
              << ", matchNumber=" << msg.matchNumber
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const CrossTrade& msg) {
    return os << "CrossTrade {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", shares=" << msg.shares
              << ", stock=" << chars(msg.stock)
              << ", crossPrice=" << msg.crossPrice
              << ", matchNumber=" << msg.matchNumber
              << ", crossType=" << msg.crossType
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const BrokenTrade& msg) {
    return os << "BrokenTrade {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", matchNumber=" << msg.matchNumber
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const NOII& msg) {
    return os << "NOII {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", pairedShares=" << msg.pairedShares
              << ", imbalanceShares=" << msg.imbalanceShares
              << ", imbalanceDirection=" << msg.imbalanceDirection
              << ", stock=" << chars(msg.stock)
              << ", farPrice=" << msg.farPrice
              << ", nearPrice=" << msg.nearPrice
              << ", currentReferencePrice=" << msg.currentReferencePrice
              << ", crossType=" << msg.crossType
              << ", priceVariationIndicator=" << msg.priceVariationIndicator
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const RPII& msg) {
    return os << "RPII {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", stock=" << chars(msg.stock)
              << ", interestFlag=" << msg.interestFlag
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const LULDAuctionCollar& msg) {
    return os << "LULDAuctionCollar {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", stock=" << chars(msg.stock)
              << ", auctionCollarReferencePrice=" << msg.auctionCollarReferencePrice
              << ", upperAuctionCollarPrice=" << msg.upperAuctionCollarPrice
              << ", lowerAuctionCollarPrice=" << msg.lowerAuctionCollarPrice
              << ", auctionCollarExtension=" << msg.auctionCollarExtension
              << " }";
}

inline std::ostream& operator<<(std::ostream& os, const DirectListingCapitalRaise& msg) {
    return os << "DirectListingCapitalRaise {"
              << " messageType=" << msg.messageType
              << ", stockLocate=" << msg.stockLocate
              << ", trackingNumber=" << msg.trackingNumber
              << ", timestamp=" << msg.timestamp
              << ", stock=" << chars(msg.stock)
              << ", openEligibilityStatus=" << msg.openEligibilityStatus
              << ", minimumAllowablePrice=" << msg.minimumAllowablePrice
              << ", maximumAllowablePrice=" << msg.maximumAllowablePrice
              << ", nearExecutionPrice=" << msg.nearExecutionPrice
              << ", nearExecutionTime=" << msg.nearExecutionTime
              << ", lowerPriceRangeCollar=" << msg.lowerPriceRangeCollar
              << ", upperPriceRangeCollar=" << msg.upperPriceRangeCollar
              << " }";
}

struct ItchMessage {
    MessageType type;

    union {
        SystemEvent               systemEvent;
        StockDirectory            stockDirectory;
        StockTradingAction        stockTradingAction;
        RegSHORestriction         regSHORestriction;
        MarketParticipantPosition marketParticipantPosition;
        MWCBDeclineLevel          mwcbDeclineLevel;
        MWCBStatus                mwcbStatus;
        IPOQuotingPeriodUpdate    ipoQuotingPeriodUpdate;
        OperationalHalt           operationalHalt;
        AddOrder                  addOrder;
        AddOrderMPID              addOrderMPID;
        OrderExecuted             orderExecuted;
        OrderExecutedWithPrice    orderExecutedWithPrice;
        OrderCancel               orderCancel;
        OrderDelete               orderDelete;
        OrderReplace              orderReplace;
        NonCrossTrade             nonCrossTrade;
        CrossTrade                crossTrade;
        BrokenTrade               brokenTrade;
        NOII                      noii;
        RPII                      rpii;
        LULDAuctionCollar         luldAuctionCollar;
        DirectListingCapitalRaise directListingCapitalRaise;
    };
};

static_assert(std::is_trivially_copyable_v<ItchMessage>);

} // namespace itch
