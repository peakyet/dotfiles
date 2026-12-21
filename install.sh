#!/bin/bash

# Resolve the repo from this script's own location, so install.sh works no matter
# where the repo is cloned or from which directory it is called.
scriptPath="${BASH_SOURCE[0]:-$0}"
scriptDir="$(cd -- "$(dirname -- "$scriptPath")" && pwd)"
path="$scriptDir/dotfiles"
allDotfiles=$(ls "$path")

# swaybg/swayidle units, waybar and the niri config reach the wallpapers through
# ~/dotfiles. If the repo was cloned elsewhere, expose it under that name so
# those home-relative references keep working.
if [ "$scriptDir" != "$HOME/dotfiles" ]; then
	if [ -e "$HOME/dotfiles" ] || [ -L "$HOME/dotfiles" ]; then
		echo "WARNING: $HOME/dotfiles already exists and is not $scriptDir;"
		echo "         wallpaper paths in niri/waybar/systemd units may be broken."
	else
		echo "linking $HOME/dotfiles -> $scriptDir"
		ln -s "$scriptDir" "$HOME/dotfiles"
	fi
fi

excludeConfigs=(
	# "alacritty"
	# "bashrc"
	# "cava"
	# "gitconfig"
	# "helix"
	# "hypr"
	"joshuto"
	# "kitty"
	# "mpd"
	# "p10k.zsh"
	# "tofi"
	"tmux.conf"
	"ueberzugpp"
	# "waybar"
	# "xinitrc"
	# "xprofile"
	# "yazi"
	# "zsh"
	# "zshrc"
	# "niri"
	"readme.md"
	"README.md"
)


linkFile(){
	# link a single file in dotfiles folder
	# args: file to be linked, linked file (full path), whether to remove the exist file or linksymbol.
	# check if the file or linksymbol exists
	if [ -e $2 -o -L $2 ]
	then
		echo "There already exist file or linksymbol: $2"
		if [ $3 ]
		then
			echo "remove $2"
			rm $2
			# echo "link file $1 to $2"
			ln -sv $1 $2
		fi
	else
		# echo "link file $1 to $2"
		ln -sv $1 $2
	fi
}

linkDotfiles(){
	# link all dotfiles in this repo
	# args: allDotfiles, whether to remove the exist file or linksymbol.
	echo "start linking dotfiles ..."
	for file in $1
	do
		# check if the file is in the exclude list
		if [[ " ${excludeConfigs[@]} " =~ " ${file} " ]]
		then
			echo "exclude ${file}"
			echo "-------------------------"
			continue
		fi

		filePath="$2/$file"
		if [ -d $filePath ]
		then
			if [[ $file = "zsh" ]]; then
				filesInFolder=$(ls "$filePath")
				linkDotfiles "$filesInFolder" $filePath $3
			elif [[ $file = "claude" ]]; then
				# ~/.claude holds runtime state, so link individual files instead of the folder
				toDir="$HOME/.claude"
				mkdir -p "$toDir"
				for subFile in $(ls "$filePath"); do
					linkFile "$filePath/$subFile" "$toDir/$subFile" $3
					echo "-------------------------"
				done
			elif [[ $file = "autostart" ]]; then
				# Preserve other apps' autostart entries in the existing directory.
				toDir="$HOME/.config/autostart"
				mkdir -p "$toDir"
				for subFile in "$filePath"/*; do
					linkFile "$subFile" "$toDir/${subFile##*/}" $3
				done
			elif [[ $file = "agents" ]]; then
				toFile="$HOME/.${file}"
				linkFile $filePath $toFile $3
			elif [[ $file = "omp" ]]; then
				# ~/.omp/agent holds runtime state (sessions, agent.db), so link individual config files
				toDir="$HOME/.omp/agent"
				mkdir -p "$toDir"
				for subFile in "$filePath"/agent/*; do
					linkFile "$subFile" "$toDir/${subFile##*/}" $3
				done
			elif [[ $file = "tern" ]]; then
				# ~/.config/tern holds runtime state (account.lock, plugins), so link individual config files
				toDir="$HOME/.config/tern"
				mkdir -p "$toDir"
				for subFile in "$filePath"/*; do
					linkFile "$subFile" "$toDir/${subFile##*/}" $3
				done
			else
				if [[ $file = "waybar" ]]; then
					sh "$filePath/build.sh" || exit 1
				fi
				toFile="$HOME/.config/${file}"
				linkFile $filePath $toFile $3
			fi
		else
			toFile="$HOME/.${file}"
			linkFile $filePath $toFile $3
		fi
		echo "-------------------------"
	done
}

if [ $1 ]
then
	if [ $1 = "force" ]
	then
		linkDotfiles "$allDotfiles" $path true
	else
		echo "Invalid argument: $1"
	fi
else
	linkDotfiles "$allDotfiles" $path
fi

# set service of niri
# source "${path}/niri/add_wants.sh"
sh "${path}/niri/add_wants.sh"
