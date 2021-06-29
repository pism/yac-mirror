package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.math.RoundingMode;
import java.text.DecimalFormat;
import java.text.NumberFormat;
import java.util.HashMap;
import java.util.Locale;
import java.util.Map;

import javax.swing.BoxLayout;
import javax.swing.ImageIcon;
import javax.swing.JButton;
import javax.swing.JCheckBox;
import javax.swing.JComboBox;
import javax.swing.JComponent;
import javax.swing.JFormattedTextField;
import javax.swing.JFormattedTextField.AbstractFormatter;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;
import javax.swing.text.InternationalFormatter;
import javax.swing.text.NumberFormatter;
import javax.swing.text.DefaultFormatterFactory;

import de.mpg.mpimet.yacgui.utils.Default;
import de.mpg.mpimet.yacgui.utils.Utils;
import de.mpg.mpimet.yacgui.xml.interpolation.AverageInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.ConservativeInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.ConservativeInterpolation.Normalisation;
import de.mpg.mpimet.yacgui.xml.interpolation.BernsteinBezierInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.CreepInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.FixedValueInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.Interpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.InterpolationMethod;
import de.mpg.mpimet.yacgui.xml.interpolation.WeightMethods;
import de.mpg.mpimet.yacgui.xml.interpolation.WeightMethods.Weighted;
import de.mpg.mpimet.yacgui.xml.interpolation.NNearestNeighborInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.RadialBasisFunctionInterpolation.RBFKernel;
import de.mpg.mpimet.yacgui.xml.interpolation.RadialBasisFunctionInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.UserFileInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.UserCallbackInterpolation;
import de.mpg.mpimet.yacgui.xml.interpolation.Source2TargetMapInterpolation;

/**
 * Copyright (c) 2013 Max-Planck-Institute for Meteorology, Hamburg.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   - Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *
 *   - Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *
 *   - Neither the name of Oracle or the names of its
 *     contributors may be used to endorse or promote products derived
 *     from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/**
 * Panel which holds combobox with interpolation options and parameters panels in case if the 
 * selected interpolation has any.
 * 
 * @author Maxim Yastremsky maxim.yastremsky@mpimet.mpg.de
 */
public class InterpolationPanel extends JPanel {

	private static final long serialVersionUID = 4936278751187365696L;

	//default comboBoxValue
	private static final String NONE_SELECTED = "None Selected";
	private static final String OPTION = "Option ";
	
	//for n-nearest neighbor
	private static final String LABEL_N = "N: ";
	private static final String LABEL_GAUSSCALE = "Gauss Scale Factor: ";
	private static final String LABEL_WEIGHTED = "Weighted: ";

	//for source2target mapping
	private static final String LABEL_SPREAD_DISTANCE = "Spread Distance: ";
	private static final String LABEL_MAX_SEARCH_DISTANCE = "Max Search Distance: ";

	//for rbf
	private static final String LABEL_RBFKERNEL = "RBF Kernel: ";
	private static final String LABEL_RBFSCALE = "RBF Scale Factor: ";

	//for conservative and average
	private static final String LABEL_CONSERVATIVE_ORDER = "Order: ";
	private static final String LABEL_ENFORCED_CONSERVATION = "Enforced conservation";
	private static final String LABEL_PARTIAL_COVERAGE = "Partial Coverage";
	private static final String LABEL_NORMALISATION = "Normalisation: ";
	private static final String LABEL_BARYCENTRIC_COORDINATE = "Barycentric coordinate";

	//for creep
	private static final String LABEL_CREEP_DISTANCE = "Creep Distance: ";
	
	//for fixed value
	private static final String LABEL_USER_VALUE = "User Value: ";
	
	//for user callback
	private static final String LABEL_USER_CALLBACK = "User Callback Function: ";

	//for user file
	private static final String LABEL_FILE = "File: ";
	
	private static final int DEFAULT_SELECTED_INDEX = 0;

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
	
	//interpolation of the current interpolation panel
	private Interpolation interpolation;
	
	private Map<String, JComponent> parameterComponents = new HashMap<String, JComponent>();

	private JComboBox<String> comboBox;

	public interface InterpolationUpdateListener {
		public void onInterpolationUpdate();
		public void onInterpolationRemoved(InterpolationPanel panel);
	}

	private InterpolationUpdateListener listener;

	private JPanel parametersPanel;

	private JLabel optionNumberLabel;

	private JButton clearButton;
	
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
	
	/**
	 * create layout of panel on the interpolation tab to show dynamic parameters panel
	 */
	private void createLayout() {
		// set up a vertical layout
		setLayout(new BoxLayout(this, BoxLayout.PAGE_AXIS));

		JPanel comboBoxPanel = new JPanel();

		// label
		optionNumberLabel = new JLabel(OPTION + String.valueOf(index));
		comboBoxPanel.add(optionNumberLabel);

		// combo box for user selection
		comboBox = new JComboBox<String>(comboBoxValues);
		comboBox.setBorder(new EmptyBorder(5, 5, 5, 5));
		
		comboBoxPanel.add(comboBox);
		
		ImageIcon clearIcon = Utils.createImageIcon("/img/close-icon.png");
		clearButton = new JButton(clearIcon);
		clearButton.addActionListener(new ActionListener() {
			
			@Override
			public void actionPerformed(ActionEvent e) {
				if (interpolation != null) {
					comboBox.setSelectedItem(NONE_SELECTED);
	
					interpolation = null;
	
					showParametersPanel(false);
				}

				listener.onInterpolationRemoved(InterpolationPanel.this);
			}
		});
		comboBoxPanel.add(clearButton);
		
		add(comboBoxPanel);

		if (interpolation != null) {
			comboBox.setSelectedItem(interpolation.getMethod().getName());
			
			JPanel interptnParametersPanel = createParametersPanel();
			if (interptnParametersPanel != null) {
				add(interptnParametersPanel);
				showInterpolationParameters();
			}
		} else {
			if (index < InterpolationsTab.DEFAULT_INTERPOLATIONS_NUMBER) {
				clearButton.setEnabled(false);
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
					showInterpolationParameters();
				}
				
				clearButton.setEnabled(index != DEFAULT_SELECTED_INDEX);
			}
		});
	}
	
	/**
	 * function for updating indexes of all next panels when one before them is removed 
	 * @param index index of panel in the interpolation list
	 */
	public void setNewIndex(int index) {
		this.index = index;
		if (optionNumberLabel != null) {
			optionNumberLabel.setText(OPTION + String.valueOf(index));
		}
	}
	
	/**
	 * show panel when showPanel is true, otherwise clear the panel
	 * @param showPanel when true, panel is selected when false, panel is removed 
	 */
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

	/**
	 * create panel depending on the current interpolation
	 * @return the panel constructed by components for all parameters of the current interpolation 
	 */
	private JPanel createParametersPanel() {
		if (interpolation == null) {
			return null;
		}
		
		InterpolationMethod method = interpolation.getMethod();

		parametersPanel = null;

		// ... following By Mark O. Pendergast, May 06, 2010 http://www.drdobbs.com
		NumberFormatter defaultFormatter = new NumberFormatter(new DecimalFormat("#.########"));
		NumberFormatter displayFormatter = 
		   new NumberFormatter(new DecimalFormat("##########0.##########"));
		NumberFormatter editFormatter = new NumberFormatter(new DecimalFormat("#.##########")); 

		switch (method) {

		case AVERAGE:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			//average partial coverage
			JCheckBox averagePartialCoverageCheckBox = new JCheckBox(LABEL_PARTIAL_COVERAGE);
			parameterComponents.put(LABEL_PARTIAL_COVERAGE, averagePartialCoverageCheckBox);
			parametersPanel.add(averagePartialCoverageCheckBox);
			
			// Weighted parameter
			JPanel averageWeightedPanel = new JPanel();
			averageWeightedPanel.add(new JLabel(LABEL_WEIGHTED));
			
			JComboBox<String> averageWeightedComboBox = new JComboBox<String>(new String[] {
					Weighted.ARITHMETIC_AVERAGE.toString(),
					Weighted.DISTANCE_WEIGHTED.toString(), 
					Weighted.BARYCENTRIC_COORDINATE.toString() });
			averageWeightedPanel.add(averageWeightedComboBox);
			
			parameterComponents.put(LABEL_WEIGHTED, averageWeightedComboBox);
			parametersPanel.add(averageWeightedPanel);
			
			break;

		case N_NEAREST_NEIGHBOR:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			// n parameter
			JPanel nPanel = new JPanel();
			nPanel.add(new JLabel(LABEL_N));
			JFormattedTextField nInputField = new JFormattedTextField();
			nInputField.setColumns(5);
			nInputField.setValue(Integer.valueOf(Default.INTERPOLATION_ATTR_N));
			nInputField.setHorizontalAlignment(JTextField.CENTER);
			nPanel.add(nInputField);
			parameterComponents.put(LABEL_N, nInputField);
			parametersPanel.add(nPanel);
			
			// gauss scale parameter
			JPanel gaussScalePanel = new JPanel();
			gaussScalePanel.add(new JLabel(LABEL_GAUSSCALE));
			JFormattedTextField gaussScaleInputField = new JFormattedTextField();
			gaussScaleInputField.setColumns(21);
			gaussScaleInputField.setValue(Double.valueOf(Default.INTERPOLATION_ATTR_GAUSS_SCALE));
			gaussScaleInputField.setHorizontalAlignment(JTextField.CENTER);

			gaussScaleInputField.setFormatterFactory(new JFormattedTextField.AbstractFormatterFactory() {

			@Override
			public AbstractFormatter getFormatter(JFormattedTextField tf) {
				// set number symbols using US symbols
				NumberFormat nf = NumberFormat.getNumberInstance(Locale.US);
				DecimalFormat format = (DecimalFormat)nf;
				format.setMaximumIntegerDigits(10);
				format.setMaximumFractionDigits(10);
				// deactivate grouping, 123456.123 but not 123,456.123 
				format.setGroupingUsed(false);
				InternationalFormatter formatter = new InternationalFormatter(format);
				formatter.setAllowsInvalid(true);
				return formatter;
				}
			});

			gaussScalePanel.add(gaussScaleInputField);
			parameterComponents.put(LABEL_GAUSSCALE, gaussScaleInputField);
			parametersPanel.add(gaussScalePanel);

			// Weighted parameter
			JPanel weightedPanel = new JPanel();
			weightedPanel.add(new JLabel(LABEL_WEIGHTED));
			
			JComboBox<String> weightedComboBox = new JComboBox<String>(new String[] {
					Weighted.DISTANCE_WEIGHTED.toString(),
					Weighted.GAUSS_WEIGHTED.toString(),
					Weighted.ARITHMETIC_AVERAGE.toString() });
			weightedPanel.add(weightedComboBox);
			parameterComponents.put(LABEL_WEIGHTED, weightedComboBox);
			parametersPanel.add(weightedPanel);
			break;

		case RADIAL_BASIS_FUNCTION:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));

			// rbf n parameter
			JPanel rbfnPanel = new JPanel();
			rbfnPanel.add(new JLabel(LABEL_N));
			JFormattedTextField rbfnInputField = new JFormattedTextField();
			rbfnInputField.setColumns(5);
			rbfnInputField.setValue(Integer.valueOf(Default.INTERPOLATION_ATTR_RBF_N));
			rbfnInputField.setHorizontalAlignment(JTextField.CENTER);
			rbfnPanel.add(rbfnInputField);
			parameterComponents.put(LABEL_N, rbfnInputField);
			parametersPanel.add(rbfnPanel);

			// rbf scale factor
			JPanel rbfScalePanel = new JPanel();
			rbfScalePanel.add(new JLabel(LABEL_RBFSCALE));
			JFormattedTextField rbfScaleInputField = new JFormattedTextField();
			rbfScaleInputField.setColumns(21);
			rbfScaleInputField.setValue(Double.valueOf(Default.INTERPOLATION_ATTR_RBF_SCALE));
			rbfScaleInputField.setHorizontalAlignment(JTextField.CENTER);

			rbfScaleInputField.setFormatterFactory(new JFormattedTextField.AbstractFormatterFactory() {

			@Override
			public AbstractFormatter getFormatter(JFormattedTextField tf) {
				// set number symbols using US symbols
				NumberFormat nf = NumberFormat.getNumberInstance(Locale.US);
				DecimalFormat format = (DecimalFormat)nf;
				format.setMaximumIntegerDigits(10);
				format.setMaximumFractionDigits(10);
				// deactivate grouping, 123456.123 but not 123,456.123 
				format.setGroupingUsed(false);
				InternationalFormatter formatter = new InternationalFormatter(format);
				formatter.setAllowsInvalid(true);
				return formatter;
				}
			});

			rbfScalePanel.add(rbfScaleInputField);
			parameterComponents.put(LABEL_RBFSCALE, rbfScaleInputField);
			parametersPanel.add(rbfScalePanel);

			// rbf kernel
			JPanel rbfKernelPanel = new JPanel();
			rbfKernelPanel.add(new JLabel(LABEL_RBFKERNEL));
			
			JComboBox<String> rbfKernelComboBox = new JComboBox<String>(new String[] {
					RBFKernel.GAUSS_KERNEL.toString() });
			rbfKernelPanel.add(rbfKernelComboBox);
			parameterComponents.put(LABEL_RBFKERNEL, rbfKernelComboBox);
			parametersPanel.add(rbfKernelPanel);
			break;
			
		case CONSERVATIVE:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));

			// conservative order
			JPanel conservativeOrderPanel = new JPanel();
			conservativeOrderPanel.add(new JLabel(LABEL_CONSERVATIVE_ORDER));
			JFormattedTextField conservativeOrderField = new JFormattedTextField();
			conservativeOrderField.setColumns(5);
			conservativeOrderField.setValue(Integer.valueOf(Default.INTERPOLATION_ATTR_CONSERVATIVE_ORDER));
			conservativeOrderField.setHorizontalAlignment(JTextField.CENTER);
			conservativeOrderPanel.add(conservativeOrderField);
			parameterComponents.put(LABEL_CONSERVATIVE_ORDER, conservativeOrderField);
			parametersPanel.add(conservativeOrderPanel);

			//enforced conservation
			JCheckBox enforcedConsrvnCheckBox = new JCheckBox(LABEL_ENFORCED_CONSERVATION); 
			parameterComponents.put(LABEL_ENFORCED_CONSERVATION, enforcedConsrvnCheckBox);
			parametersPanel.add(enforcedConsrvnCheckBox);
			
			// partial coverage
			JCheckBox partialCoverageCheckBox = new JCheckBox(LABEL_PARTIAL_COVERAGE);
			parameterComponents.put(LABEL_PARTIAL_COVERAGE, partialCoverageCheckBox);
			parametersPanel.add(partialCoverageCheckBox);
			
			// normalisation
			JPanel normalisationPanel = new JPanel();
			normalisationPanel.add(new JLabel(LABEL_NORMALISATION));
			JComboBox<String> normalisationComboBox = new JComboBox<String>(new String[] {
					Normalisation.FRACAREA.toString(), Normalisation.DESTAREA.toString() });
			normalisationPanel.add(normalisationComboBox);
			parameterComponents.put(LABEL_NORMALISATION, normalisationComboBox);
			parametersPanel.add(normalisationPanel);
			break;

		case BERNSTEIN_BEZIER:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));			
			break;

		case CREEP:
			parametersPanel = new JPanel();
			// user value
			JLabel creepDistanceLabel = new JLabel(LABEL_CREEP_DISTANCE);
			JFormattedTextField creepDistanceInputField = new JFormattedTextField();
			creepDistanceInputField.setColumns(10);
			creepDistanceInputField.setValue(Integer.valueOf(Default.INTERPOLATION_ATTR_CREEP_DISTANCE));
			creepDistanceInputField.setHorizontalAlignment(JTextField.CENTER);
			
			parametersPanel.add(creepDistanceLabel);
			parameterComponents.put(LABEL_CREEP_DISTANCE, creepDistanceInputField);
			parametersPanel.add(creepDistanceInputField);
			break;

		case FIXED_VALUE:
			parametersPanel = new JPanel();
			// user value
			JLabel userValueLabel = new JLabel(LABEL_USER_VALUE);
			JFormattedTextField userValueInputField = new JFormattedTextField();
			userValueInputField.setColumns(21);
			userValueInputField.setValue(Double.valueOf(Default.INTERPOLATION_ATTR_USER_VALUE));
			userValueInputField.setHorizontalAlignment(JTextField.CENTER);
			
			userValueInputField.setFormatterFactory(new JFormattedTextField.AbstractFormatterFactory() {

			@Override
			public AbstractFormatter getFormatter(JFormattedTextField tf) {
				// set number symbols using US symbols
				NumberFormat nf = NumberFormat.getNumberInstance(Locale.US);
				DecimalFormat format = (DecimalFormat)nf;
				format.setMaximumIntegerDigits(10);
				format.setMaximumFractionDigits(10);
				// deactivate grouping, 123456.123 but not 123,456.123 
				format.setGroupingUsed(false);
				InternationalFormatter formatter = new InternationalFormatter(format);
				// allow user to enter any inputs at first time no matter valid or not,
				// check the validation when finish the edit of this field
				formatter.setAllowsInvalid(true);
				return formatter;
				}
			});

			parametersPanel.add(userValueLabel);
			parameterComponents.put(LABEL_USER_VALUE, userValueInputField);
			parametersPanel.add(userValueInputField);
			break;

		case USER_CALLBACK:
			parametersPanel = new JPanel();

			// user callback
			JLabel userCallbackLabel = new JLabel(LABEL_USER_CALLBACK);
			JFormattedTextField userCallbackInputField = new JFormattedTextField();
			userCallbackInputField.setColumns(30);
			userCallbackInputField.setValue(Default.INTERPOLATION_ATTR_USER_CALLBACK);
			userCallbackInputField.setHorizontalAlignment(JTextField.LEFT);
			
			userCallbackInputField.setHorizontalAlignment(JTextField.LEFT);

			parametersPanel.add(userCallbackLabel);
			parameterComponents.put(LABEL_USER_CALLBACK, userCallbackInputField);
			parametersPanel.add(userCallbackInputField);
			break;

		case USER_FILE:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			//file name
			FilenamePanel filenamePanel = new FilenamePanel();
			parametersPanel.add(filenamePanel);
			parameterComponents.put(LABEL_FILE, filenamePanel);
			break;

		case SOURCE2TARGET_MAP:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			// spread distance parameter
			JPanel spreadDistancePanel = new JPanel();
			spreadDistancePanel.add(new JLabel(LABEL_SPREAD_DISTANCE));
			JFormattedTextField spreadDistanceInputField = new JFormattedTextField();
			spreadDistanceInputField.setColumns(21);
			spreadDistanceInputField.setValue(Double.valueOf(Default.INTERPOLATION_ATTR_SPREAD_DISTANCE));
			spreadDistanceInputField.setHorizontalAlignment(JTextField.CENTER);

			spreadDistanceInputField.setFormatterFactory(new JFormattedTextField.AbstractFormatterFactory() {

			@Override
			public AbstractFormatter getFormatter(JFormattedTextField tf) {
				// set number symbols using US symbols
				NumberFormat nf = NumberFormat.getNumberInstance(Locale.US);
				DecimalFormat format = (DecimalFormat)nf;
				format.setMaximumIntegerDigits(10);
				format.setMaximumFractionDigits(10);
				// deactivate grouping, 123456.123 but not 123,456.123 
				format.setGroupingUsed(false);
				InternationalFormatter formatter = new InternationalFormatter(format);
				formatter.setAllowsInvalid(true);
				return formatter;
				}
			});

			spreadDistancePanel.add(spreadDistanceInputField);
			parameterComponents.put(LABEL_SPREAD_DISTANCE, spreadDistanceInputField);
			parametersPanel.add(spreadDistancePanel);
			
			// max search distance parameter
			JPanel maxSearchDistancePanel = new JPanel();
			maxSearchDistancePanel.add(new JLabel(LABEL_MAX_SEARCH_DISTANCE));
			JFormattedTextField maxSearchDistanceInputField = new JFormattedTextField();
			maxSearchDistanceInputField.setColumns(21);
			maxSearchDistanceInputField.setValue(Double.valueOf(Default.INTERPOLATION_ATTR_MAX_SEARCH_DISTANCE));
			maxSearchDistanceInputField.setHorizontalAlignment(JTextField.CENTER);

			maxSearchDistanceInputField.setFormatterFactory(new JFormattedTextField.AbstractFormatterFactory() {

			@Override
			public AbstractFormatter getFormatter(JFormattedTextField tf) {
				// set number symbols using US symbols
				NumberFormat nf = NumberFormat.getNumberInstance(Locale.US);
				DecimalFormat format = (DecimalFormat)nf;
				format.setMaximumIntegerDigits(10);
				format.setMaximumFractionDigits(10);
				// deactivate grouping, 123456.123 but not 123,456.123 
				format.setGroupingUsed(false);
				InternationalFormatter formatter = new InternationalFormatter(format);
				formatter.setAllowsInvalid(true);
				return formatter;
				}
			});

			maxSearchDistancePanel.add(maxSearchDistanceInputField);
			parameterComponents.put(LABEL_MAX_SEARCH_DISTANCE, maxSearchDistanceInputField);
			parametersPanel.add(maxSearchDistancePanel);

			// Weighted parameter
			JPanel spreadWeightedPanel = new JPanel();
			spreadWeightedPanel.add(new JLabel(LABEL_WEIGHTED));
			
			JComboBox<String> spreadWeightedComboBox = new JComboBox<String>(new String[] {
					Weighted.DISTANCE_WEIGHTED.toString(),
					Weighted.ARITHMETIC_AVERAGE.toString() });
			/**
			 * JComboBox<String> spreadWeightedComboBox = new JComboBox<String>(new String[] {
					Weighted.DISTANCE_WEIGHTED.toString(),
					Weighted.GAUSS_WEIGHTED.toString(),
					Weighted.ARITHMETIC_AVERAGE.toString() });
			*/
			spreadWeightedPanel.add(spreadWeightedComboBox);
			parameterComponents.put(LABEL_WEIGHTED, spreadWeightedComboBox);
			parametersPanel.add(spreadWeightedPanel);
			break;

		default:
			break;
		}
	    return parametersPanel;
	}

	/**
 	 * set the parameter values according to the method
	 */
	private void showInterpolationParameters() {
		InterpolationMethod method = interpolation.getMethod();
		
		// according to the method, set the parameter values
		switch (method) {
		case AVERAGE:
			AverageInterpolation average = (AverageInterpolation) interpolation;
			JCheckBox averagePartialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			averagePartialCoverageCheckBox.setSelected(average.getPartialCoverage());
			
			@SuppressWarnings("unchecked")
			JComboBox<String> averageWeightedComboBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			averageWeightedComboBox.setSelectedItem(average.getWeighted().toString());
			break;

		case N_NEAREST_NEIGHBOR:
			NNearestNeighborInterpolation nnearestNeighbor = (NNearestNeighborInterpolation) interpolation;
			JFormattedTextField gausswgtInputField = (JFormattedTextField) parameterComponents.get(LABEL_GAUSSCALE);
			gausswgtInputField.setText(String.valueOf(nnearestNeighbor.getGaussWgt()));

			JFormattedTextField nInputField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			nInputField.setText(String.valueOf(nnearestNeighbor.getN()));

			@SuppressWarnings("unchecked")
			JComboBox<String> weightedComboBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			weightedComboBox.setSelectedItem(nnearestNeighbor.getWeighted().toString());
			break;

		case RADIAL_BASIS_FUNCTION:
			RadialBasisFunctionInterpolation radialBasisFunction = (RadialBasisFunctionInterpolation) interpolation;
			
			JFormattedTextField rbfnField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			rbfnField.setText(String.valueOf(radialBasisFunction.getN()));

			JFormattedTextField rbfScaleField = (JFormattedTextField) parameterComponents.get(LABEL_RBFSCALE);
			rbfScaleField.setText(String.valueOf(radialBasisFunction.getRBFScaleFactor()));

			@SuppressWarnings("unchecked")
			JComboBox<String> kernelComboBox = (JComboBox<String>) parameterComponents.get(LABEL_RBFKERNEL);
			kernelComboBox.setSelectedItem(radialBasisFunction.getRBFKernel().toString());
			break;

		case CONSERVATIVE:
			ConservativeInterpolation conservative = (ConservativeInterpolation) interpolation;
			
			JFormattedTextField conservativeOrderField = (JFormattedTextField) parameterComponents.get(LABEL_CONSERVATIVE_ORDER);
			conservativeOrderField.setText(String.valueOf(conservative.getConservativeOrder()));

			JCheckBox enforcedConsrvnCheckBox = (JCheckBox) parameterComponents.get(LABEL_ENFORCED_CONSERVATION);
			enforcedConsrvnCheckBox.setSelected(conservative.getEnforcedConservation()); 
			
			JCheckBox partialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			partialCoverageCheckBox.setSelected(conservative.getPartialCoverage());
			
			@SuppressWarnings("unchecked")
			JComboBox<String> normalisationComboBox = (JComboBox<String>) parameterComponents.get(LABEL_NORMALISATION);
			normalisationComboBox.setSelectedItem(conservative.getNormalisation().toString());
			break;

		case BERNSTEIN_BEZIER:
			BernsteinBezierInterpolation bernsteinBezier = (BernsteinBezierInterpolation) interpolation;
			break;

		case CREEP:
			CreepInterpolation creep = (CreepInterpolation) interpolation;
			
			JFormattedTextField creepDistanceInputField = (JFormattedTextField) parameterComponents.get(LABEL_CREEP_DISTANCE);
			creepDistanceInputField.setText(String.valueOf(creep.getCreepDistance()));
			break;

		case FIXED_VALUE:
			FixedValueInterpolation fixedValue = (FixedValueInterpolation) interpolation;
			
			JFormattedTextField userValueInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_VALUE);
			userValueInputField.setText(String.valueOf(fixedValue.getUserValue()));
			break;

		case USER_CALLBACK:
			UserCallbackInterpolation userCallbackInterpolation = (UserCallbackInterpolation) interpolation;

			JFormattedTextField userCallbackInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_CALLBACK);
			userCallbackInputField.setText(userCallbackInterpolation.getUserCallbackFunction());
			break;

		case USER_FILE:
			UserFileInterpolation userFileInterpolation = (UserFileInterpolation) interpolation;
			
			FilenamePanel filenamePanel = (FilenamePanel) parameterComponents.get(LABEL_FILE);
			String filename = userFileInterpolation.getFilename();
			
			filenamePanel.setFilename(filename);			
			break;

		case SOURCE2TARGET_MAP:
			Source2TargetMapInterpolation source2TargetMap = (Source2TargetMapInterpolation) interpolation;

			JFormattedTextField spreadWeightInputField = (JFormattedTextField) parameterComponents.get(LABEL_SPREAD_DISTANCE);
			spreadWeightInputField.setText(String.valueOf(source2TargetMap.getSpreadDistance()));

			JFormattedTextField maxSearchDistanceInputField = (JFormattedTextField) parameterComponents.get(LABEL_MAX_SEARCH_DISTANCE);
			maxSearchDistanceInputField.setText(String.valueOf(source2TargetMap.getMaxSearchDistance()));

			@SuppressWarnings("unchecked")
			JComboBox<String> spreadWeightedComboBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			spreadWeightedComboBox.setSelectedItem(source2TargetMap.getWeighted().toString());
			break;

		default:
			break;
		}
	}
	
	/**
	* get the parameter values according to the method, at the end of each case stores informations in to the member object interpolation
	*/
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
			
			@SuppressWarnings("unchecked")
			JComboBox<String> averageWeightedComboBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			String averageWeightedValue = (String) averageWeightedComboBox.getSelectedItem();
			
			interpolation = new AverageInterpolation(averagePartialCoverage, Weighted.objectFromString(averageWeightedValue));
			break;

		case N_NEAREST_NEIGHBOR:
			JFormattedTextField nInputField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			String nValue = nInputField.getText();

			JFormattedTextField gausswgtInputField = (JFormattedTextField) parameterComponents.get(LABEL_GAUSSCALE);
			String gausswgtValue = gausswgtInputField.getText();

			@SuppressWarnings("unchecked")
			JComboBox<String> weightedComboBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			String weightedValue = (String) weightedComboBox.getSelectedItem();

			interpolation = new NNearestNeighborInterpolation(Double.valueOf(gausswgtValue), Integer.valueOf(nValue), 
					Weighted.objectFromString(weightedValue));
			break;
	
		case RADIAL_BASIS_FUNCTION:
			JFormattedTextField rbfnInputField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			String rbfnValue = rbfnInputField.getText();

			JFormattedTextField rbfScaleInputField = (JFormattedTextField) parameterComponents.get(LABEL_RBFSCALE);
			String rbfscaleValue = rbfScaleInputField.getText();

			@SuppressWarnings("unchecked")
			JComboBox<String> rbfkernelComboBox = (JComboBox<String>) parameterComponents.get(LABEL_RBFKERNEL);
			String rbfkernelValue = (String) rbfkernelComboBox.getSelectedItem();
			
			interpolation = new RadialBasisFunctionInterpolation(Integer.valueOf(rbfnValue),
					RBFKernel.objectFromString(rbfkernelValue), Double.valueOf(rbfscaleValue));
			break;

		case CONSERVATIVE:
			JFormattedTextField conservativeOrderField = (JFormattedTextField) parameterComponents.get(LABEL_CONSERVATIVE_ORDER);
			String conservativeOrderValue = conservativeOrderField.getText();

			JCheckBox enforcedConsrvnCheckBox = (JCheckBox) parameterComponents.get(LABEL_ENFORCED_CONSERVATION);
			boolean enforcedConservation = enforcedConsrvnCheckBox.isSelected();
			
			JCheckBox partialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			boolean partialCoverage = partialCoverageCheckBox.isSelected();
			
			@SuppressWarnings("unchecked")
			JComboBox<String> normalisationComboBox = (JComboBox<String>) parameterComponents.get(LABEL_NORMALISATION);
			String normalisationValue = (String) normalisationComboBox.getSelectedItem();
			
			Normalisation normalisation = Normalisation.objectFromString(normalisationValue);
			interpolation = new ConservativeInterpolation(Integer.valueOf(conservativeOrderValue), enforcedConservation, 
					partialCoverage, normalisation);
			break;

		case BERNSTEIN_BEZIER:
			// no parameter 
			break;

		case CREEP:
			JFormattedTextField creepDistanceInputField = (JFormattedTextField) parameterComponents.get(LABEL_CREEP_DISTANCE);
			String creepDistance = creepDistanceInputField.getText();
			interpolation = new CreepInterpolation(Integer.valueOf(creepDistance));
			break;

		case FIXED_VALUE:
			JFormattedTextField userValueInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_VALUE);
			String userValue = userValueInputField.getText();
			interpolation = new FixedValueInterpolation(Double.valueOf(userValue));
			break;

		case USER_CALLBACK:
			JFormattedTextField userCallbackInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_CALLBACK);
			String userCallback = userCallbackInputField.getText();
			interpolation = new UserCallbackInterpolation(userCallback);
			break;

		case USER_FILE:
			FilenamePanel filenamePanel = (FilenamePanel) parameterComponents.get(LABEL_FILE);
			String filePath = filenamePanel.getFilename();

			interpolation = new UserFileInterpolation(filePath);
			break;

		case SOURCE2TARGET_MAP:
			JFormattedTextField spreadDistanceInputField = (JFormattedTextField) parameterComponents.get(LABEL_SPREAD_DISTANCE);
			String spreadDistanceValue = spreadDistanceInputField.getText();

			JFormattedTextField maxSearchDistanceInputField = (JFormattedTextField) parameterComponents.get(LABEL_MAX_SEARCH_DISTANCE);
			String maxSearchDistanceValue = maxSearchDistanceInputField.getText();

			@SuppressWarnings("unchecked")
			JComboBox<String> spreadWeightedComboBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			String spreadWeightedValue = (String) spreadWeightedComboBox.getSelectedItem();

			interpolation = new Source2TargetMapInterpolation(
          Double.valueOf(spreadDistanceValue), 
          Double.valueOf(maxSearchDistanceValue), 
					Weighted.objectFromString(spreadWeightedValue));

			break;

		default:
			break;
		}
	}
}
