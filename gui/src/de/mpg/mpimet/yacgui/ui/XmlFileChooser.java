package de.mpg.mpimet.yacgui.ui;

import java.io.File;

import javax.swing.JFileChooser;
import javax.swing.JPanel;
import javax.swing.filechooser.FileFilter;
import javax.swing.filechooser.FileNameExtensionFilter;

import de.mpg.mpimet.yacgui.utils.ConsoleErrorHandler;

/**
 * File chooser for opening XML files.
 */
public class XmlFileChooser {

	private static final String FILTER_DESCRIPTION = "XML files";
	private static final String FILTER_FILE_EXTENSION = "xml";
	private static final String CANCEL_LOG = "File choosing action has been cancelled.";
	
	private static File lastUsedDirectory = null;
	private static String lastUsedFileName = "coupling.xml";

	/**
	 * Creates JFileChooser for opening a File.
	 * 
	 * <p>
	 * Filters files with '.xml' extension.
	 * 
	 * <p>
	 * If use cancels file choosing dialog, returned File will be null.
	 * 
	 * @return File chosen by user
	 */
	public static File chooseFileOpen(JPanel parentPanel) {
		JFileChooser fileChooser = new JFileChooser(lastUsedDirectory);
		FileFilter filter = new FileNameExtensionFilter(FILTER_DESCRIPTION, FILTER_FILE_EXTENSION);
		fileChooser.addChoosableFileFilter(filter);
		int status = fileChooser.showOpenDialog(parentPanel);
		
		File file = null;
		if (status == JFileChooser.APPROVE_OPTION) {
			file = fileChooser.getSelectedFile();
			if (file != null) {
				lastUsedDirectory = file.getParentFile();
			}
		} else if (status == JFileChooser.CANCEL_OPTION) {
			ConsoleErrorHandler.verbose(CANCEL_LOG);
		}
		return file;
	}

	/**
	 * Creates JFileChooser for saving a File.<br>
	 * 
	 * @return File chosen by user
	 */
	public static File chooseFileSave(JPanel parentPanel) {
		JFileChooser fileChooser = new JFileChooser(lastUsedDirectory);
		fileChooser.setSelectedFile(new File(lastUsedFileName));
		int status = fileChooser.showSaveDialog(parentPanel);
		
		File destinationFile = null;
		if (status == JFileChooser.APPROVE_OPTION) {
			destinationFile = fileChooser.getSelectedFile();
			if (destinationFile != null) {
				lastUsedDirectory = destinationFile.getParentFile();
				lastUsedFileName =  destinationFile.getName();
			}
		} else if (status == JFileChooser.CANCEL_OPTION) {
			ConsoleErrorHandler.verbose(CANCEL_LOG);
		}
		return destinationFile;
	}
}
