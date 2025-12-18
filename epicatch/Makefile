# epicatch/Makefile

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -I../include -I../../given_files/src/network-api

SRCDIR   := src
OBJDIR   := build
TARGET   := epicatch

# On compile *tous* les .cpp du dossier src/
SRCS     := $(wildcard $(SRCDIR)/*.cpp)
OBJS     := $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(SRCS))
DEPS     := $(OBJS:.o=.d)

.PHONY: all clean

all: $(TARGET)

# Link de l'exécutable epicatch
$(TARGET): $(OBJS)
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -o $@ $^

# Compilation de chaque .cpp en .o + dépendances
$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -MMD -c $< -o $@

# Inclusion automatique des .d
-include $(DEPS)

clean:
	rm -rf $(OBJDIR) $(TARGET)
