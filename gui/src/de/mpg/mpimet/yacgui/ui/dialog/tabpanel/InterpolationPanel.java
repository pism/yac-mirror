package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.awt.Color;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.io.File;
import java.util.HashMap;
import java.util.Map;

import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JComboBox;
import javax.swing.JComponent;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

import de.mpg.mpimet.yacgui.ui.XmlFileChooser;
import de.mpg.mpimet.yacgui.utils.Default;
import de.mpg.mpimet.yacgui.xml.interpolation.AverageInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.ConservativeInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.ConservativeInterpolation.Normalisation;
import de.mpg.mpimet.yacgui.xml.interpolation.FixedValueInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.Interpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.InterpolationMethod;
import de.mpg.mpimet.yacgui.xml.interpolation.NNearestNeighborInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.NNearestNeighborInterpolation.Weighted;
import de.mpg.mpimet.yacgui.xml.interpolation.PatchRecoveryInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.UserFileInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.UserFileInterpolation.YacLocation;

/**
 * Panel which holds comboxbox with interpolation options and parameters panels in case if the 
 * selected interpolation has any.
 * 
 * @author Maxim Yastremsky maxim.yastremsky@mpimet.mpg.de
 */
public class InterpolationPanel extends JPanel {

	private static final long serialVersionUID = 4936278751187365696L;

	private static final String NONE_SELECTED = "none selected";
	private static final String OPTION = "Option ";
	
	//for n-nearest neighbor
	private static final String LABEL_N = "n: ";
	private static final String LABEL_WEIGHTED = "Weighted: ";
	
	//for conservative and average
	private static final String LABEL_ENFORCED_CONSERVATION = "enforced_conservation: ";
	private static final String LABEL_PARTIAL_COVERAGE = "partial coverage: ";
	private static final String LABEL_NORMALISATION = "normalisation: ";
	
	//for patch-recovery
	private static final String LABEL_ALLOW_EXTRAPOLATION = "allow extrapolation: ";
	private static final String LABEL_EXTEND_SOURCE_PATCH = "extend source patch: ";
	private static final String LABEL_POLYNOMIAL_ORDER = "polynomial order: ";
	private static final String LABEL_GAUSS_ORDER = "gauss order: ";
	
	//for fixed value
	private static final String LABEL_USER_VALUE = "user value: ";
	
	//for user file
	private static final String LABEL_FILE = "file: ";
	private static final String LABEL_YAC_LOCATION = "YAC location: ";
	
	private static final int DEFAULT_SELECTED_INDEX = 0;

	private static final String LABEL_BROWSE = "Browse";
	private static final String FILE_NOT_AVAILABLE = "File is not available";
	
	private static String[] comboBoxValues;
	
	static {
		int size = InterpolationMethod.values().length;
		comboBoxValues = new String[size + 1]; //plus NONE_SELECTED
		
		int i = 0;
		comboBoxValues[0] = NONE_SELECTED;
		for (InterpolationMethod method : InterpolationMethod.values()) {
			comboBoxValues[++i] = method.getName();
		}
	}

	private int index;
	
	private Interpolation interpolation;
	
	private Map<String, JComponent> parameterComponents = new HashMap<String, JComponent>();

	private JComboBox<String> comboBox;

	public interface InterpolationUpdateListener {
		public void onInterpolationUpdate();
	}

	private InterpolationUpdateListener listener;

	private JPanel parametersPanel;
	private JLabel filenameMessageLabel;
	
	public InterpolationPanel(InterpolationUpdateListener listener, int index) {
		this(listener, index, null);
	}

	public InterpolationPanel(InterpolationUpdateListener listener, int index, Interpolation interpolation) {
		this.index = index;
		this.listener = listener;
		this.interpolation = interpolation;
		createLayout();
	}

	public Interpolation getInterpolation() {
		collectInterpolationParameters();
		return interpolation;
	}

	private void createLayout() {
		// set up a vertical layout
		setLayout(new BoxLayout(this, BoxLayout.PAGE_AXIS));

		// JComboBox selector
		JPanel comboBoxPanel = new JPanel();

		// label
		JLabel label = new JLabel(OPTION + String.valueOf(index));
		comboBoxPanel.add(label);

		// combo box for user selection
		comboBox = new JComboBox<String>(comboBoxValues);
		comboBox.setBorder(new EmptyBorder(5, 5, 5, 5));
		
		comboBoxPanel.add(comboBox);
		add(comboBoxPanel);

		if (interpolation != null) {
			comboBox.setSelectedItem(interpolation.getMethod().getName());
			
			JPanel interptnParametersPanel = createParametersPanel();
			if (interptnParametersPanel != null) {
				add(interptnParametersPanel);
				showInterpolationParameters();
			}
		}
		
		comboBox.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				int index = comboBox.getSelectedIndex();
				
				if (index == DEFAULT_SELECTED_INDEX) { //none_selected
					interpolation = null;
					showParametersPanel(false);
				} else {
					String method = comboBoxValues[index];
					
					interpolation = Default.defaultInterpolation(method);
					showParametersPanel(true);
				}
			}
		});
	}

	protected void showParametersPanel(boolean showPanel) {
		if (parametersPanel != null) {
			remove(parametersPanel);
			listener.onInterpolationUpdate();
		}

		if (showPanel) {
			
			createParametersPanel();
			
			if (parametersPanel != null) {
				add(parametersPanel);
				listener.onInterpolationUpdate();
			}
		}
	}

	private JPanel createParametersPanel() {
		if (interpolation == null) {
			return null;
		}
		
		InterpolationMethod method = interpolation.getMethod();

		parametersPanel = null;
		switch (method) {
		case AVERAGE:
			parametersPanel = new JPanel();
			
			//average partial coverage
			JPanel averagePartialCoveragePanel = new JPanel();
			averagePartialCoveragePanel.add(new JLabel(LABEL_PARTIAL_COVERAGE));
			JCheckBox averagePartialCoverageCheckBox = new JCheckBox();
			averagePartialCoveragePanel.add(averagePartialCoverageCheckBox);
			parameterComponents.put(LABEL_PARTIAL_COVERAGE, averagePartialCoverageCheckBox);
			parametersPanel.add(averagePartialCoveragePanel);
			break;
		case N_NEAREST_NEIGHBOR:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			// n parameter
			JPanel nPanel = new JPanel();
			nPanel.add(new JLabel(LABEL_N));
			JFormattedTextField nInputField = new JFormattedTextField();
			nInputField.setColumns(5);
			nInputField.setValue(new Integer(Default.INTERPOLATION_ATTR_N));
			nInputField.setHorizontalAlignment(JTextField.RIGHT);
			nPanel.add(nInputField);
			
			parametersPanel.add(nPanel);
			parameterComponents.put(LABEL_N, nInputField);
			
			// Weighted parameter
			JPanel weightedPanel = new JPanel();
			weightedPanel.add(new JLabel(LABEL_WEIGHTED));
			
			JComboBox<String> weightedComboBox = new JComboBox<String>(new String[] {
					Weighted.DISTANCE_WEIGHTED.toString(), Weighted.ARITHMETIC_AVERAGE.toString() });
			weightedPanel.add(weightedComboBox);
			parameterComponents.put(LABEL_WEIGHTED, weightedComboBox);
			parametersPanel.add(weightedPanel);
			break;
		case CONSERVATIVE:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			//enforced conservation
			JPanel enforcedConsrvnPanel = new JPanel();
			enforcedConsrvnPanel.add(new JLabel(LABEL_ENFORCED_CONSERVATION));
			JCheckBox enforcedConsrvnCheckBox = new JCheckBox(); 
			enforcedConsrvnPanel.add(enforcedConsrvnCheckBox);
			parameterComponents.put(LABEL_ENFORCED_CONSERVATION, enforcedConsrvnCheckBox);
			parametersPanel.add(enforcedConsrvnPanel);
			
			// partial coverage
			JPanel partialCoveragePanel = new JPanel();
			partialCoveragePanel.add(new JLabel(LABEL_PARTIAL_COVERAGE));
			JCheckBox partialCoverageCheckBox = new JCheckBox();
			partialCoveragePanel.add(partialCoverageCheckBox);
			parameterComponents.put(LABEL_PARTIAL_COVERAGE, partialCoverageCheckBox);
			parametersPanel.add(partialCoveragePanel);
			
			// normalisation
			JPanel normalisationPanel = new JPanel();
			normalisationPanel.add(new JLabel(LABEL_NORMALISATION));
			JComboBox<String> normalisationComboBox = new JComboBox<String>(new String[] {
					Normalisation.FRACAREA.toString(), Normalisation.DESTAREA.toString() });
			normalisationPanel.add(normalisationComboBox);
			parameterComponents.put(LABEL_NORMALISATION, normalisationComboBox);
			parametersPanel.add(normalisationPanel);
			break;
		case PATCH_RECOVERY:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			//allow extrapolation
			JPanel allowExtrapolPanel = new JPanel();
			allowExtrapolPanel.add(new JLabel(LABEL_ALLOW_EXTRAPOLATION));
			JCheckBox allowExtrapolCheckBox = new JCheckBox();
			allowExtrapolPanel.add(allowExtrapolCheckBox);
			parameterComponents.put(LABEL_ALLOW_EXTRAPOLATION, allowExtrapolCheckBox);
			parametersPanel.add(allowExtrapolPanel);
			
			//extend Source Patch
			JPanel extendSourcePatchPanel = new JPanel();
			extendSourcePatchPanel.add(new JLabel(LABEL_EXTEND_SOURCE_PATCH));
			JFormattedTextField extendSourcePatchField = new JFormattedTextField();
			extendSourcePatchField.setColumns(5);
			extendSourcePatchField.setValue(new Integer(Default.INTERPOLATION_ATTR_EXTEND_SOURCE_PATCH));
			extendSourcePatchField.setHorizontalAlignment(JTextField.RIGHT);
			extendSourcePatchPanel.add(extendSourcePatchField);
			parameterComponents.put(LABEL_EXTEND_SOURCE_PATCH, extendSourcePatchField);
			parametersPanel.add(extendSourcePatchPanel);
			
			// polynomial order
			JPanel polynomialOrderPanel = new JPanel();
			polynomialOrderPanel.add(new JLabel(LABEL_POLYNOMIAL_ORDER));
			JFormattedTextField polynomialOrderField = new JFormattedTextField();
			polynomialOrderField.setColumns(5);
			polynomialOrderField.setValue(new Integer(Default.INTERPOLATION_ATTR_POLYNOMIAL_ORDER));
			polynomialOrderField.setHorizontalAlignment(JTextField.RIGHT);
			polynomialOrderPanel.add(polynomialOrderField);
			parameterComponents.put(LABEL_POLYNOMIAL_ORDER, polynomialOrderField);
			parametersPanel.add(polynomialOrderPanel);
			
			// gauss order
			JPanel gaussOrder = new JPanel();
			gaussOrder.add(new JLabel(LABEL_GAUSS_ORDER));
			JFormattedTextField gaussOrderField = new JFormattedTextField();
			gaussOrderField.setColumns(5);
			gaussOrderField.setValue(new Integer(Default.INTERPOLATION_ATTR_GAUSS_ORDER));
			gaussOrderField.setHorizontalAlignment(JTextField.RIGHT);
			gaussOrder.add(gaussOrderField);
			parameterComponents.put(LABEL_GAUSS_ORDER, gaussOrderField);
			parametersPanel.add(gaussOrder);
			break;
		case FIXED_VALUE:
			parametersPanel = new JPanel();
			// user value
			JLabel userValueLabel = new JLabel(LABEL_USER_VALUE);
			JFormattedTextField userValueInputField = new JFormattedTextField();
			userValueInputField.setColumns(10);
			userValueInputField.setValue(new Double(Default.INTERPOLATION_ATTR_USER_VALUE));
			userValueInputField.setHorizontalAlignment(JTextField.RIGHT);
			parametersPanel.add(userValueLabel);
			parametersPanel.add(userValueInputField);
			parameterComponents.put(LABEL_USER_VALUE, userValueInputField);
			break;
		case USER_FILE:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			//file name
			JPanel filenamePanel = new JPanel();
			filenamePanel.add(new JLabel(LABEL_FILE));
			final JTextField filenameField = new JTextField(20);
			filenamePanel.add(filenameField);
			JButton browseButton = new JButton(LABEL_BROWSE);
			filenamePanel.add(browseButton);
			browseButton.addActionListener(new ActionListener() {
				
				@Override
				public void actionPerformed(ActionEvent e) {
					File file = XmlFileChooser.chooseFileOpen(InterpolationPanel.this);
					if (file != null) {
						filenameField.setText(file.getAbsolutePath());
						if (filenameMessageLabel.isVisible()) {
							filenameMessageLabel.setVisible(false);
							listener.onInterpolationUpdate();
						}
					}
				}
			});
			
			parametersPanel.add(filenamePanel);

			filenameMessageLabel = new JLabel(FILE_NOT_AVAILABLE);
			parametersPanel.add(filenameMessageLabel);
			filenameMessageLabel.setVisible(false);
			filenameMessageLabel.setForeground(Color.RED);
			
			parameterComponents.put(LABEL_FILE, filenameField);
			
			JPanel yacLocationPanel = new JPanel();
			yacLocationPanel.add(new JLabel(LABEL_YAC_LOCATION));
			JComboBox<String> yacLocationComboBox = new JComboBox<String>(new String[] {
					YacLocation.CELL.toString(), YacLocation.EDGE.toString(), YacLocation.CORNER.toString()});
			yacLocationPanel.add(yacLocationComboBox);
			parameterComponents.put(LABEL_YAC_LOCATION, yacLocationComboBox);
			parametersPanel.add(yacLocationPanel);
			break;
		default:
			break;
		}

		return parametersPanel;
	}

	private void showInterpolationParameters() {
		InterpolationMethod method = interpolation.getMethod();
		
		// according to the method, set the parameter values
		switch (method) {
		case AVERAGE:
			AverageInterpolation average = (AverageInterpolation) interpolation;
			JCheckBox averagePartialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			averagePartialCoverageCheckBox.setSelected(average.getPartialCoverage());
			break;
		case N_NEAREST_NEIGHBOR:
			NNearestNeighborInterpolation nnearestNeighbor = (NNearestNeighborInterpolation) interpolation;
			
			JFormattedTextField nInputField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			nInputField.setText(String.valueOf(nnearestNeighbor.getN()));
			
			@SuppressWarnings("unchecked")
			JComboBox<String> weightedCheckBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			weightedCheckBox.setSelectedItem(nnearestNeighbor.getWeighted().toString());
			break;
		case CONSERVATIVE:
			ConservativeInterpolation conservative = (ConservativeInterpolation) interpolation;
			
			JCheckBox enforcedConsrvnCheckBox = (JCheckBox) parameterComponents.get(LABEL_ENFORCED_CONSERVATION);
			enforcedConsrvnCheckBox.setSelected(conservative.getEnforcedConservation()); 
			
			JCheckBox partialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			partialCoverageCheckBox.setSelected(conservative.getPartialCoverage());
			
			@SuppressWarnings("unchecked")
			JComboBox<String> normalisationComboBox = (JComboBox<String>) parameterComponents.get(LABEL_NORMALISATION);
			normalisationComboBox.setSelectedItem(conservative.getNormalisation().toString());
			break;
		case PATCH_RECOVERY:
			PatchRecoveryInterpolation patchRecovery = (PatchRecoveryInterpolation) interpolation;
			
			JCheckBox allowExtrapolationCheckBox = (JCheckBox) parameterComponents.get(LABEL_ALLOW_EXTRAPOLATION);
			allowExtrapolationCheckBox.setSelected(patchRecovery.isAllowExtrapolation());
			
			JFormattedTextField extendSourcePatchField = (JFormattedTextField) parameterComponents.get(LABEL_EXTEND_SOURCE_PATCH);
			extendSourcePatchField.setText(String.valueOf(patchRecovery.getExtendSourcePatch()));
			
			JFormattedTextField polynomialOrderField = (JFormattedTextField) parameterComponents.get(LABEL_POLYNOMIAL_ORDER);
			polynomialOrderField.setText(String.valueOf(patchRecovery.getPolynomialOrder()));
			
			JFormattedTextField gaussOrderField = (JFormattedTextField) parameterComponents.get(LABEL_GAUSS_ORDER);
			gaussOrderField.setText(String.valueOf(patchRecovery.getGaussOrder()));
			break;
		case FIXED_VALUE:
			FixedValueInterpolation fixedValue = (FixedValueInterpolation) interpolation;
			
			JFormattedTextField userValueInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_VALUE);
			userValueInputField.setText(String.valueOf(fixedValue.getUserValue()));
			break;
		case USER_FILE:
			UserFileInterpolation userFileInterpolation = (UserFileInterpolation) interpolation;
			
			JTextField fileField = (JTextField) parameterComponents.get(LABEL_FILE);
			String filename = userFileInterpolation.getFilename();
			
			fileField.setText(filename);
			
			checkFileExistence(filename);
			
			@SuppressWarnings("unchecked")
			JComboBox<String> yacLocationComboBox = (JComboBox<String>) parameterComponents.get(LABEL_YAC_LOCATION);
			yacLocationComboBox.setSelectedItem(userFileInterpolation.getYacLocation().toString());
			break;
		default:
			break;
		}
	}
	
	/**
	 * Checks the existence of the file and reports if file is not available
	 * 
	 * @param filename - path to the file
	 */
	private void checkFileExistence(String filename) {
		if (filenameMessageLabel == null) {
			return;
		}
		
		if (filename == null || !(new File(filename).exists())) {
			if (!filenameMessageLabel.isVisible()) {
				filenameMessageLabel.setVisible(true);
				listener.onInterpolationUpdate();
			}
		} else {
			if (filenameMessageLabel.isVisible()) {
				filenameMessageLabel.setVisible(false);
				listener.onInterpolationUpdate();
			}
		}
		
	}

	private void collectInterpolationParameters() {
		if (interpolation == null) { //no interpolation is selected, just return
			return; 
		}
		
		InterpolationMethod method = interpolation.getMethod();
		
		// according to the method, get the parameter values
		switch (method) {
		case AVERAGE:
			JCheckBox averagePartialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			boolean averagePartialCoverage = (averagePartialCoverageCheckBox.isSelected());
			interpolation = new AverageInterpolation(averagePartialCoverage);
			break;
		case N_NEAREST_NEIGHBOR:
			JFormattedTextField nInputField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			String nValue = nInputField.getText();
			
			@SuppressWarnings("unchecked")
			JComboBox<String> weightedComboBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			String weightedValue = (String) weightedComboBox.getSelectedItem();
			
			interpolation = new NNearestNeighborInterpolation(Integer.valueOf(nValue), 
					Weighted.objectFromString(weightedValue));
			break;
		case CONSERVATIVE:
			JCheckBox enforcedConsrvnCheckBox = (JCheckBox) parameterComponents.get(LABEL_ENFORCED_CONSERVATION);
			boolean enforcedConservation = enforcedConsrvnCheckBox.isSelected();
			
			JCheckBox partialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			boolean partialCoverage = partialCoverageCheckBox.isSelected();
			
			@SuppressWarnings("unchecked")
			JComboBox<String> normalisationComboBox = (JComboBox<String>) parameterComponents.get(LABEL_NORMALISATION);
			String normalisationValue = (String) normalisationComboBox.getSelectedItem();
			
			Normalisation normalisation = Normalisation.objectFromString(normalisationValue);
			interpolation = new ConservativeInterpolation(enforcedConservation, 
					partialCoverage, normalisation);
			break;
		case PATCH_RECOVERY:
			JCheckBox allowExtrapolationCheckBox = (JCheckBox) parameterComponents.get(LABEL_ALLOW_EXTRAPOLATION);
			boolean allowExtrapolation = allowExtrapolationCheckBox.isSelected();
			
			JFormattedTextField extendSourcePatchField = (JFormattedTextField) parameterComponents.get(LABEL_EXTEND_SOURCE_PATCH);
			String extendSourcePatchValue = extendSourcePatchField.getText();
			
			JFormattedTextField polynomialOrderField = (JFormattedTextField) parameterComponents.get(LABEL_POLYNOMIAL_ORDER);
			String polynomialOrderValue = polynomialOrderField.getText();
			
			JFormattedTextField gaussOrderField = (JFormattedTextField) parameterComponents.get(LABEL_GAUSS_ORDER);
			String gaussOrderValue = gaussOrderField.getText();
			
			interpolation = new PatchRecoveryInterpolation(allowExtrapolation, Integer.valueOf(extendSourcePatchValue), 
					Integer.valueOf(polynomialOrderValue), Integer.valueOf(gaussOrderValue));
			break;
		case FIXED_VALUE:
			JFormattedTextField userValueInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_VALUE);
			String userValue = userValueInputField.getText();
			interpolation = new FixedValueInterpolation(Double.valueOf(userValue));
			break;
		case USER_FILE:
			JTextField fileField = (JTextField) parameterComponents.get(LABEL_FILE);
			String filePath = fileField.getText();
			
			checkFileExistence(filePath);
			
			@SuppressWarnings("unchecked")
			JComboBox<String> yacLocationComboBox = (JComboBox<String>) parameterComponents.get(LABEL_YAC_LOCATION);
			String yacLocationValue = (String) yacLocationComboBox.getSelectedItem();
			
			YacLocation yacLocation = YacLocation.objectFromString(yacLocationValue);
			interpolation = new UserFileInterpolation(filePath, yacLocation);
			break;
		default:
			break;
		}
	}
}
