#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <itch_parser.hpp>
#include <messages.hpp>

#include <fcntl.h>
#include <optional>
#include <stdexcept>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {

uint16_t read16(const uint8_t* pointer) {
    return static_cast<uint16_t>(pointer[0] << 8 | pointer[1]);
}

uint32_t read32(const uint8_t* pointer) {
    return static_cast<uint32_t>(pointer[0]) << 24 |
           static_cast<uint32_t>(pointer[1]) << 16 |
           static_cast<uint32_t>(pointer[2]) << 8 |
           static_cast<uint32_t>(pointer[3]);
}

uint64_t read48(const uint8_t* pointer) {
    return static_cast<uint64_t>(pointer[0]) << 40 |
           static_cast<uint64_t>(pointer[1]) << 32 |
           static_cast<uint64_t>(pointer[2]) << 24 |
           static_cast<uint64_t>(pointer[3]) << 16 |
           static_cast<uint64_t>(pointer[4]) << 8 |
           static_cast<uint64_t>(pointer[5]);
}

uint64_t read64(const uint8_t* pointer) {
    return static_cast<uint64_t>(pointer[0]) << 56 |
           static_cast<uint64_t>(pointer[1]) << 48 |
           static_cast<uint64_t>(pointer[2]) << 40 |
           static_cast<uint64_t>(pointer[3]) << 32 |
           static_cast<uint64_t>(pointer[4]) << 24 |
           static_cast<uint64_t>(pointer[5]) << 16 |
           static_cast<uint64_t>(pointer[6]) << 8 |
           static_cast<uint64_t>(pointer[7]);
}

template <size_t N>
std::array<char, N> readChars(const uint8_t* pointer) {
    std::array<char, N> arr;
    for (size_t i = 0; i < N; ++i) {
        arr[i] = static_cast<char>(pointer[i]);
    }
    return arr;
}

} // namespace

namespace itch {

ITCHParser::ITCHParser(const char* filePath) {
    fileDescriptor_ = open(filePath, O_RDONLY);
    if (fileDescriptor_ == -1) {
        throw std::runtime_error("Failed to open ITCH file during open");
    }

    struct stat statBuffer;
    int         fstatRcode = fstat(fileDescriptor_, &statBuffer);
    if (fstatRcode == -1) {
        close(fileDescriptor_);
        throw std::runtime_error("Failed to open ITCH file during fstat");
    }
    fileSize_ = statBuffer.st_size;

    void* mapped =
        mmap(nullptr, fileSize_, PROT_READ, MAP_PRIVATE, fileDescriptor_, 0);
    if (mapped == MAP_FAILED) {
        close(fileDescriptor_);
        throw std::runtime_error("Failed to open ITCH file during mmap");
    }

    itchData_   = static_cast<const uint8_t*>(mapped);
    itchOffset_ = 0;
}

ITCHParser::~ITCHParser() {
    munmap(const_cast<void*>(static_cast<const void*>(itchData_)), fileSize_);
    close(fileDescriptor_);
}

std::optional<ItchMessage> ITCHParser::next() {
    while (itchOffset_ < fileSize_) {
        size_t messageLength =
            itchData_[itchOffset_] << 8 | itchData_[itchOffset_ + 1];
        itchOffset_ += 2;
        size_t newItchOffset = itchOffset_ + messageLength;

        auto messageType = static_cast<MessageType>(itchData_[itchOffset_]);
        const uint8_t* messagePointer = itchData_ + itchOffset_;

        ItchMessage message;

        switch (messageType) {
        case MessageType::SystemEvent: {
            message.type        = messageType;
            message.systemEvent = SystemEvent{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .eventCode      = static_cast<char>(messagePointer[11]),
            };
            break;
        }
        case MessageType::StockDirectory: {
            message.type           = messageType;
            message.stockDirectory = StockDirectory{
                .messageType         = messageType,
                .stockLocate         = read16(messagePointer + 1),
                .trackingNumber      = read16(messagePointer + 3),
                .timestamp           = read48(messagePointer + 5),
                .stock               = readChars<8>(messagePointer + 11),
                .marketCategory      = static_cast<char>(messagePointer[19]),
                .financialStatus     = static_cast<char>(messagePointer[20]),
                .roundLotSize        = read32(messagePointer + 21),
                .roundLotsOnly       = static_cast<char>(messagePointer[25]),
                .issueClassification = static_cast<char>(messagePointer[26]),
                .issueSubType        = readChars<2>(messagePointer + 27),
                .authenticity        = static_cast<char>(messagePointer[29]),
                .shortSaleThreshold  = static_cast<char>(messagePointer[30]),
                .ipoFlag             = static_cast<char>(messagePointer[31]),
                .luldRefPriceTier    = static_cast<char>(messagePointer[32]),
                .etpFlag             = static_cast<char>(messagePointer[33]),
                .etpLeverageFactor   = read32(messagePointer + 34),
                .inverseIndicator    = static_cast<char>(messagePointer[38]),
            };
            break;
        }
        case MessageType::StockTradingAction: {
            message.type               = messageType;
            message.stockTradingAction = StockTradingAction{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .stock          = readChars<8>(messagePointer + 11),
                .tradingState   = static_cast<char>(messagePointer[19]),
                .reserved       = static_cast<char>(messagePointer[20]),
                .reason         = readChars<4>(messagePointer + 21),
            };
            break;
        }
        case MessageType::RegSHORestriction: {
            message.type              = messageType;
            message.regSHORestriction = RegSHORestriction{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .stock          = readChars<8>(messagePointer + 11),
                .regSHOAction   = static_cast<char>(messagePointer[19]),
            };
            break;
        }
        case MessageType::MarketParticipantPosition: {
            message.type                      = messageType;
            message.marketParticipantPosition = MarketParticipantPosition{
                .messageType            = messageType,
                .stockLocate            = read16(messagePointer + 1),
                .trackingNumber         = read16(messagePointer + 3),
                .timestamp              = read48(messagePointer + 5),
                .mpid                   = readChars<4>(messagePointer + 11),
                .stock                  = readChars<8>(messagePointer + 15),
                .primaryMarketMaker     = static_cast<char>(messagePointer[23]),
                .marketMakerMode        = static_cast<char>(messagePointer[24]),
                .marketParticipantState = static_cast<char>(messagePointer[25]),
            };
            break;
        }
        case MessageType::MWCBDeclineLevel: {
            message.type             = messageType;
            message.mwcbDeclineLevel = MWCBDeclineLevel{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .level1         = read64(messagePointer + 11),
                .level2         = read64(messagePointer + 19),
                .level3         = read64(messagePointer + 27),
            };
            break;
        }
        case MessageType::MWCBStatus: {
            message.type       = messageType;
            message.mwcbStatus = MWCBStatus{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .breachedLevel  = static_cast<char>(messagePointer[11]),
            };
            break;
        }
        case MessageType::IPOQuotingPeriodUpdate: {
            message.type                   = messageType;
            message.ipoQuotingPeriodUpdate = IPOQuotingPeriodUpdate{
                .messageType             = messageType,
                .stockLocate             = read16(messagePointer + 1),
                .trackingNumber          = read16(messagePointer + 3),
                .timestamp               = read48(messagePointer + 5),
                .stock                   = readChars<8>(messagePointer + 11),
                .ipoQuotationReleaseTime = read32(messagePointer + 19),
                .ipoQuotationReleaseQualifier =
                    static_cast<char>(messagePointer[23]),
                .ipoPrice = read32(messagePointer + 24),
            };
            break;
        }
        case MessageType::OperationalHalt: {
            message.type            = messageType;
            message.operationalHalt = OperationalHalt{
                .messageType           = messageType,
                .stockLocate           = read16(messagePointer + 1),
                .trackingNumber        = read16(messagePointer + 3),
                .timestamp             = read48(messagePointer + 5),
                .stock                 = readChars<8>(messagePointer + 11),
                .marketCode            = static_cast<char>(messagePointer[19]),
                .operationalHaltAction = static_cast<char>(messagePointer[20]),
            };
            break;
        }
        case MessageType::AddOrder: {
            message.type     = messageType;
            message.addOrder = AddOrder{
                .messageType          = messageType,
                .stockLocate          = read16(messagePointer + 1),
                .trackingNumber       = read16(messagePointer + 3),
                .timestamp            = read48(messagePointer + 5),
                .orderReferenceNumber = read64(messagePointer + 11),
                .buySellIndicator     = static_cast<char>(messagePointer[19]),
                .shares               = read32(messagePointer + 20),
                .stock                = readChars<8>(messagePointer + 24),
                .price                = read32(messagePointer + 32),
            };
            break;
        }
        case MessageType::AddOrderMPID: {
            message.type         = messageType;
            message.addOrderMPID = AddOrderMPID{
                .messageType          = messageType,
                .stockLocate          = read16(messagePointer + 1),
                .trackingNumber       = read16(messagePointer + 3),
                .timestamp            = read48(messagePointer + 5),
                .orderReferenceNumber = read64(messagePointer + 11),
                .buySellIndicator     = static_cast<char>(messagePointer[19]),
                .shares               = read32(messagePointer + 20),
                .stock                = readChars<8>(messagePointer + 24),
                .price                = read32(messagePointer + 32),
                .attribution          = readChars<4>(messagePointer + 36),
            };
            break;
        }
        case MessageType::OrderExecuted: {
            message.type          = messageType;
            message.orderExecuted = OrderExecuted{
                .messageType          = messageType,
                .stockLocate          = read16(messagePointer + 1),
                .trackingNumber       = read16(messagePointer + 3),
                .timestamp            = read48(messagePointer + 5),
                .orderReferenceNumber = read64(messagePointer + 11),
                .executedShares       = read32(messagePointer + 19),
                .matchNumber          = read64(messagePointer + 23),
            };
            break;
        }
        case MessageType::OrderExecutedWithPrice: {
            message.type                   = messageType;
            message.orderExecutedWithPrice = OrderExecutedWithPrice{
                .messageType          = messageType,
                .stockLocate          = read16(messagePointer + 1),
                .trackingNumber       = read16(messagePointer + 3),
                .timestamp            = read48(messagePointer + 5),
                .orderReferenceNumber = read64(messagePointer + 11),
                .executedShares       = read32(messagePointer + 19),
                .matchNumber          = read64(messagePointer + 23),
                .printable            = static_cast<char>(messagePointer[31]),
                .executionPrice       = read32(messagePointer + 32),
            };
            break;
        }
        case MessageType::OrderCancel: {
            message.type        = messageType;
            message.orderCancel = OrderCancel{
                .messageType          = messageType,
                .stockLocate          = read16(messagePointer + 1),
                .trackingNumber       = read16(messagePointer + 3),
                .timestamp            = read48(messagePointer + 5),
                .orderReferenceNumber = read64(messagePointer + 11),
                .cancelledShares      = read32(messagePointer + 19),
            };
            break;
        }
        case MessageType::OrderDelete: {
            message.type        = messageType;
            message.orderDelete = OrderDelete{
                .messageType          = messageType,
                .stockLocate          = read16(messagePointer + 1),
                .trackingNumber       = read16(messagePointer + 3),
                .timestamp            = read48(messagePointer + 5),
                .orderReferenceNumber = read64(messagePointer + 11),
            };
            break;
        }
        case MessageType::OrderReplace: {
            message.type         = messageType;
            message.orderReplace = OrderReplace{
                .messageType                  = messageType,
                .stockLocate                  = read16(messagePointer + 1),
                .trackingNumber               = read16(messagePointer + 3),
                .timestamp                    = read48(messagePointer + 5),
                .originalOrderReferenceNumber = read64(messagePointer + 11),
                .newOrderReferenceNumber      = read64(messagePointer + 19),
                .shares                       = read32(messagePointer + 27),
                .price                        = read32(messagePointer + 31),
            };
            break;
        }
        case MessageType::NonCrossTrade: {
            message.type          = messageType;
            message.nonCrossTrade = NonCrossTrade{
                .messageType          = messageType,
                .stockLocate          = read16(messagePointer + 1),
                .trackingNumber       = read16(messagePointer + 3),
                .timestamp            = read48(messagePointer + 5),
                .orderReferenceNumber = read64(messagePointer + 11),
                .buySellIndicator     = static_cast<char>(messagePointer[19]),
                .shares               = read32(messagePointer + 20),
                .stock                = readChars<8>(messagePointer + 24),
                .price                = read32(messagePointer + 32),
                .matchNumber          = read64(messagePointer + 36),
            };
            break;
        }
        case MessageType::CrossTrade: {
            message.type       = messageType;
            message.crossTrade = CrossTrade{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .shares         = read64(messagePointer + 11),
                .stock          = readChars<8>(messagePointer + 19),
                .crossPrice     = read32(messagePointer + 27),
                .matchNumber    = read64(messagePointer + 31),
                .crossType      = static_cast<char>(messagePointer[39]),
            };
            break;
        }
        case MessageType::BrokenTrade: {
            message.type        = messageType;
            message.brokenTrade = BrokenTrade{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .matchNumber    = read64(messagePointer + 11),
            };
            break;
        }
        case MessageType::NOII: {
            message.type = messageType;
            message.noii = NOII{
                .messageType           = messageType,
                .stockLocate           = read16(messagePointer + 1),
                .trackingNumber        = read16(messagePointer + 3),
                .timestamp             = read48(messagePointer + 5),
                .pairedShares          = read64(messagePointer + 11),
                .imbalanceShares       = read64(messagePointer + 19),
                .imbalanceDirection    = static_cast<char>(messagePointer[27]),
                .stock                 = readChars<8>(messagePointer + 28),
                .farPrice              = read32(messagePointer + 36),
                .nearPrice             = read32(messagePointer + 40),
                .currentReferencePrice = read32(messagePointer + 44),
                .crossType             = static_cast<char>(messagePointer[48]),
                .priceVariationIndicator =
                    static_cast<char>(messagePointer[49]),
            };
            break;
        }
        case MessageType::RPII: {
            message.type = messageType;
            message.rpii = RPII{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .stock          = readChars<8>(messagePointer + 11),
                .interestFlag   = static_cast<char>(messagePointer[19]),
            };
            break;
        }
        case MessageType::LULDAuctionCollar: {
            message.type              = messageType;
            message.luldAuctionCollar = LULDAuctionCollar{
                .messageType    = messageType,
                .stockLocate    = read16(messagePointer + 1),
                .trackingNumber = read16(messagePointer + 3),
                .timestamp      = read48(messagePointer + 5),
                .stock          = readChars<8>(messagePointer + 11),
                .auctionCollarReferencePrice = read32(messagePointer + 19),
                .upperAuctionCollarPrice     = read32(messagePointer + 23),
                .lowerAuctionCollarPrice     = read32(messagePointer + 27),
                .auctionCollarExtension      = read32(messagePointer + 31),
            };
            break;
        }
        case MessageType::DirectListingCapitalRaise: {
            message.type                      = messageType;
            message.directListingCapitalRaise = DirectListingCapitalRaise{
                .messageType           = messageType,
                .stockLocate           = read16(messagePointer + 1),
                .trackingNumber        = read16(messagePointer + 3),
                .timestamp             = read48(messagePointer + 5),
                .stock                 = readChars<8>(messagePointer + 11),
                .openEligibilityStatus = static_cast<char>(messagePointer[19]),
                .minimumAllowablePrice = read32(messagePointer + 20),
                .maximumAllowablePrice = read32(messagePointer + 24),
                .nearExecutionPrice    = read32(messagePointer + 28),
                .nearExecutionTime     = read64(messagePointer + 32),
                .lowerPriceRangeCollar = read32(messagePointer + 40),
                .upperPriceRangeCollar = read32(messagePointer + 44),
            };
            break;
        }
        default:
            std::cerr << "Unknown ITCH message type: "
                      << static_cast<char>(messageType) << '\n';
            itchOffset_ = newItchOffset;
            continue;
        }

        itchOffset_ = newItchOffset;

        return message;
    } // while

    return std::nullopt;
}

} // namespace itch
