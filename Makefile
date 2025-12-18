# Makefile racine – construit epicatch et epifight

# 1. Outils et options
CXX      := g++
CXXFLAGS := -std=c++17 -Wall \
            -I epicatch/include \
            -I epifight/include \
            -I given_files/src/network-api

# 2. Dossiers
SRC_DIR_EPC    := epicatch/src
SRC_DIR_EPF    := epifight/src
OBJ_DIR        := build

# 3. Sources et objets
EPC_SRCS       := $(wildcard $(SRC_DIR_EPC)/*.cpp)
EPF_SRCS       := $(wildcard $(SRC_DIR_EPF)/*.cpp)

EPC_OBJS       := $(patsubst $(SRC_DIR_EPC)/%.cpp,$(OBJ_DIR)/epicatch/%.o,$(EPC_SRCS))
EPF_OBJS       := $(patsubst $(SRC_DIR_EPF)/%.cpp,$(OBJ_DIR)/epifight/%.o,$(EPF_SRCS))

EPC_DEPS       := $(EPC_OBJS:.o=.d)
EPF_DEPS       := $(EPF_OBJS:.o=.d)

# 4. Binaries finaux
EPC_BIN        := epicatch/epicatch
EPF_BIN        := epifight/epifight

# --------------------------------------------------------------------
# Règle par défaut : tout compiler
# --------------------------------------------------------------------
all: $(EPC_BIN) $(EPF_BIN)

# --------------------------------------------------------------------
# Linkers
# --------------------------------------------------------------------
$(EPC_BIN): $(EPC_OBJS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(EPF_BIN): $(EPF_OBJS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) $^ -o $@

# --------------------------------------------------------------------
# Compilation des .cpp en .o + génération des .d
# --------------------------------------------------------------------
$(OBJ_DIR)/epicatch/%.o: $(SRC_DIR_EPC)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

$(OBJ_DIR)/epifight/%.o: $(SRC_DIR_EPF)/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

# --------------------------------------------------------------------
# Inclusion des dépendances
# --------------------------------------------------------------------
-include $(EPC_DEPS) $(EPF_DEPS)

# --------------------------------------------------------------------
# Nettoyage
# --------------------------------------------------------------------
clean:
	rm -rf $(OBJ_DIR) $(EPC_BIN) $(EPF_BIN)

.PHONY: all clean
