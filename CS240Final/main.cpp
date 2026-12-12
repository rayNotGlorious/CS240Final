#include <iostream>
#include <fstream>
#include <bit>
#include <vector>
#include <cstddef>
#include <random>
#include <span>
#include <string_view>
#include <algorithm>

constexpr size_t CHUNK_COUNT { 2 };
constexpr size_t BYTE_COUNT { 1024 };

constexpr bool USE_RANDOMIZED { false };
constexpr std::string_view DATA_STRING { "CS 240 is a graduate level course in operating systems, covering classic and new papers in virtual memory management, synchronization and communication, file systems, protection and security, extensions and fault tolerance, systems for machine learning, and the history and experience of systems programming. Most of the work in this course consists of reading journal and conference papers. We will usually cover one paper for each class meeting. This class is primarily discussion based, and attendance and active participation are required. We expect you to read the papers carefully before the relevant class session; class time will not be used to rehash the material in the papers. Instead, it will be used to highlight the important points and discuss some of the more interesting features. There will be as much as 10-15 hours of reading per week. This course will have reading questions (approximately one per class meeting) and one or two medium-sized programming assignments. All submitted work for this course must by directly written by the submitting student(s). Using generative AI tools to complete the reading question or programming projects (e.g. generating text) is prohibited. We'll also have a midterm and final exam. See the Exams section below." };

static_assert(CHUNK_COUNT * CHUNK_COUNT <= (USE_RANDOMIZED ? BYTE_COUNT : DATA_STRING.size()), "Every piece of every chunk must have at least one byte.");

static std::vector<std::byte> random(size_t count) {
	std::random_device rd;
	std::mt19937 gen(rd());
	std::uniform_int_distribution<unsigned int> dist(0, 255);
	
	std::vector<std::byte> bytes(count);
	std::generate(bytes.begin(), bytes.end(), [&]() {
		return static_cast<std::byte>(dist(gen));
	});

	return bytes;
}

static uint64_t calculateCheckSum(std::span<const std::byte> chunk) {
	uint64_t total {};

	for (const auto byte : chunk) {
		total += std::popcount(std::to_integer<uint8_t>(byte));
	}

	return total;
}

static std::vector<std::span<const std::byte>> chunkify(const std::vector<std::byte>& bytes, const size_t chunk_count) {
	std::vector<std::span<const std::byte>> res {};
	
	size_t curr {};
	for (size_t i {}; i < chunk_count; ++i) {
		size_t chunk_size { bytes.size() / chunk_count };
		if (i < bytes.size() % chunk_count) {
			++chunk_size;
		}

		std::span<const std::byte> sub = std::span(bytes).subspan(curr, chunk_size);
		res.push_back(sub);

		curr += chunk_size;
	}

	return res;
}

static uint64_t calculateMessageCheckSum(const std::vector<std::span<const std::byte>>& chunks, size_t chunk_count) {
	size_t checksum {};

	for (int i {}; i < chunks.size(); ++i) {
		const size_t below_chunk_count { i < chunks[i].size() % chunk_count };
		const bool below { i < below_chunk_count };
		const size_t min_chunk_size { chunks[i].size() / chunk_count };

		checksum += calculateCheckSum(chunks[i].subspan(i * min_chunk_size + (below ? i : below_chunk_count), min_chunk_size + (below ? 1 : 0)));
	}

	return checksum;
}

int main() {
	std::vector<std::byte> bytes;
	if constexpr (USE_RANDOMIZED) {
		bytes = random(BYTE_COUNT);
	} else {
		bytes = std::vector<std::byte>(DATA_STRING.size());

		std::transform(DATA_STRING.begin(), DATA_STRING.end(), bytes.begin(), [](char c) {
			return std::byte(c);
		});
	}

	
	std::vector<std::span<const std::byte>> chunks { chunkify(bytes, CHUNK_COUNT) };
	const size_t before { calculateMessageCheckSum(chunks, CHUNK_COUNT) };

	const size_t left { chunks.size() / 4 };
	const size_t right { 3 * chunks.size() / 4 };
	std::swap(chunks[left], chunks[right]);

	const size_t after { calculateMessageCheckSum(chunks, CHUNK_COUNT) };

	std::cout << "Before swapping: " << before << "\nAfter swapping: " << after;
	std::swap(chunks[left], chunks[right]);
	std::cout << "\n\nBefore swapping reverted: " << after << "\nAfter swapping reverted: " << calculateMessageCheckSum(chunks, CHUNK_COUNT) << std::endl;
}